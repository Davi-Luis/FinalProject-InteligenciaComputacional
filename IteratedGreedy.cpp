#include "IteratedGreedy.hpp"
#include <limits>
#include <algorithm>

// best[i*n+j]  = melhor custo i→j usando hubs de H (até 2 intermediários)
// d_hub[k*n+j] = menor custo hub k → destino j (com até 1 hub intermediário)
// Custo: O(n² · p)
static void computeBest(const double* c, const std::vector<int>& hubs,
                        int n, double alpha, double* best, double* d_hub) {
    constexpr double INF = std::numeric_limits<double>::infinity();
    const int p = (int)hubs.size();

    // Passo 1a: d_hub[h][j] = min_{h' in H} (alpha*c[h][h'] + c[h'][j])
    for (int k = 0; k < p; ++k) {
        const int hk = hubs[k];
        const double* c_hk = c + hk * n;
        for (int j = 0; j < n; ++j) {
            double v = c_hk[j];
            for (int k2 = 0; k2 < p; ++k2) {
                const int h2 = hubs[k2];
                const double cand = alpha * c_hk[h2] + c[h2 * n + j];
                if (cand < v) v = cand;
            }
            d_hub[k * n + j] = v;
        }
    }

    // Passo 1b: best[i][j] = min_h (c[i][h] + d_hub[h][j])
    for (int i = 0; i < n; ++i) {
        const double* c_i = c + i * n;
        for (int j = 0; j < n; ++j) {
            double v = INF;
            for (int k = 0; k < p; ++k) {
                const double cand = c_i[hubs[k]] + d_hub[k * n + j];
                if (cand < v) v = cand;
            }
            best[i * n + j] = v;
        }
    }
}


static void computeGain(const double* c, const double* w,
                        const std::vector<int>& hubs,
                        const std::vector<char>& isHub,
                        int n, double alpha,
                        const double* best,
                        std::vector<double>& gain,
                        double* d_t) {
    constexpr double INF = std::numeric_limits<double>::infinity();
    const int p = (int)hubs.size();

    for (int t = 0; t < n; ++t) {
        if (isHub[t]) continue;

        const double* c_t = c + t * n;

        // d_t[j] = min_{h in H U {t}} (alpha*c[t][h] + c[h][j])
        for (int j = 0; j < n; ++j) {
            double v = c_t[j];
            for (int k = 0; k < p; ++k) {
                const int h = hubs[k];
                const double cand = alpha * c_t[h] + c[h * n + j];
                if (cand < v) v = cand;
            }
            d_t[j] = v;
        }

        // bw_i = min_{h in H} (c[i][h] + alpha*c[h][t])
        for (int i = 0; i < n; ++i) {
            if (isHub[i]) continue;
            const double* c_i = c + i * n;
            const double* w_i = w + i * n;

            double bw = INF;
            for (int k = 0; k < p; ++k) {
                const int h = hubs[k];
                const double cand = c_i[h] + alpha * c[h * n + t];
                if (cand < bw) bw = cand;
            }
            const double c_it = c_i[t];

            for (int j = 0; j < n; ++j) {
                const double dem = w_i[j];
                if (dem == 0.0) continue;

                double nb = best[i * n + j];
                const double opt1 = c_it + d_t[j];
                if (opt1 < nb) nb = opt1;
                const double opt2 = bw + c_t[j];
                if (opt2 < nb) nb = opt2;

                const double imp = best[i * n + j] - nb;
                if (imp > 0.0) gain[t] += imp * dem;
            }
        }
    }
}

void IteratedGreedy::computeStaticG(const Problem& prob) { //para cada cidade da rede, calcula o custo de ser hub, e guarda em g(t) estática
    const int n = prob.n, S = prob.numScenarios;
    double sum = 0.0;
    g.assign(prob.n, 0.0);  
    for (int i = 0; i < n; i++){ //cidades de origem
        for (int c = 0; c < S; c++){ //todos os cenarios
            for (int j = 0; j < n; j++){ //todas as cidades de destino
                sum += prob.getCost(c, i, j) * prob.getDemand(c, i, j);
            }
        }
        g[i] = sum;
        sum = 0;
    }

}

void IteratedGreedy::computeAdaptiveG(
        const Problem& prob, const Solution& sol, int p_used,
        std::vector<double>& gainOut) {
    const int n = prob.n, p = p_used, M = prob.numScenarios;   // <-- p = p_used

    std::vector<int>  hubs(sol.nodes.begin(), sol.nodes.begin() + p);
    std::vector<char> isHub(n, 0);
    for (int h : hubs) isHub[h] = 1;

    std::fill(gainOut.begin(), gainOut.end(), 0.0);

    for (int s = 0; s < M; ++s) {
        const double* c_s = prob.costMatrix(s);
        const double* w_s = prob.demandMatrix(s);

        computeBest(c_s, hubs, n, prob.alpha, best.data(), d_hub.data());
        computeGain(c_s, w_s, hubs, isHub, n, prob.alpha,
                    best.data(), gainOut, d_t.data());
    }
}

Solution IteratedGreedy::constructAdaptive(const Problem& prob, RNG& rng,
                                           double alphaRcl) {
    const int n = prob.n, p = prob.p;
    Solution sol(n);   // sol.nodes já é [0, 1, ..., n-1]

    // --- Passo 1: primeiro hub pela g estática (menor é melhor) --- Necessária para a escolha do primeiro hub
    std::sort(sol.nodes.begin(), sol.nodes.end(),
              [&](int a, int b){ return g[a] < g[b]; });
    const int rcl1 = std::max(1, (int)std::ceil(alphaRcl * n));
    std::swap(sol.nodes[0], sol.nodes[rng.randInt(0, rcl1 - 1)]);

    // --- Passos 2..p: g adaptativa + RCL (maior é melhor) ---
    for (int k = 1; k < p; ++k) {
        computeAdaptiveG(prob, sol, k, gain);
        std::sort(sol.nodes.begin() + k, sol.nodes.end(),
                  [&](int a, int b){ return gain[a] > gain[b]; });
        const int rclK = std::max(1, (int)std::ceil(alphaRcl * (n - k)));
        std::swap(sol.nodes[k], sol.nodes[k + rng.randInt(0, rclK - 1)]);
    }

    return sol;
}



Solution IteratedGreedy::run(const Problem& prob, RNG& rng,
                             const Solution& initSol) {
    Solution current = initSol;
    current.evaluate(prob);
    Solution best = current;
    int noImprove = 0;

    for (int it = 0; it < maxTotalIter && noImprove < maxIterNoImprove; ++it) {
        Solution destroyed = current;   // cópia; não mexe em initSol durante a iteração

        int escolhido = 0;
        int p_atual = prob.p;

        
        int d_escolhido = rng.randInt(std::min(d/2,1), std::min(prob.p/2, 2*d));
        
        for(int i=0; i<d_escolhido; i++){
            escolhido = rng.randInt(0, p_atual-1);
            destroyed.swapPositions(escolhido, p_atual - 1);
            p_atual --;
        }

        // Agora, as fases:

        // Reconstrução aleatória de metade do que foi destruído:
        int base = prob.p;

        for(int i=0; i<d_escolhido / 2; i++){
            escolhido = rng.randInt(base, prob.n - 1);
            
            // Garante que nennhum dos hubs excluídos estará apto a reinclusão, pois a base incrementa e sempre os coloca na zona de exclusão
            destroyed.swapPositions(p_atual, escolhido);   // p_atual = n2; escolhido = HA
            destroyed.swapPositions(escolhido, base);      // escolhido = n1; base = HA

            base++;
            p_atual++;
        }

        // Chama construtor que leva as qualidades para o restante (Aqui não sei se deveria ser um puramente guloso ou o guloso randomzado adaptativo)


            // --- FASE 2: reconstrução gulosa adaptativa (preenche o restante) ---
        for (int i = d_escolhido / 2; i < d_escolhido; ++i) {
            computeAdaptiveG(prob, destroyed, p_atual, gain);   // gain é membro; sol tem p_atual hubs
            int bestPos = -1;
            double bestGainVal = -1.0;
            for (int pos = p_atual; pos < prob.n; ++pos) {
                const int t = destroyed.nodes[pos];
                if (gain[t] > bestGainVal) {
                    bestGainVal = gain[t];
                    bestPos = pos;
                }
            }
            if (bestPos < 0) break;
            destroyed.swapPositions(p_atual, bestPos);
            p_atual++;
        }

        // Garantia: p_atual == prob.p (todos os hubs reinseridos)
        // assert(p_atual == prob.p);

        // --- AVALIAÇÃO + BUSCA LOCAL ---
        destroyed.evaluate(prob);
        localSearch(prob, destroyed);


        if (destroyed.cost < current.cost - 1e-12){
            current = destroyed;
            noImprove = 0;
            if (destroyed.cost < best.cost) best = destroyed;
        } else {
            ++noImprove;
        }
    }
    return best;
}

void IteratedGreedy::localSearch(const Problem& prob, Solution& sol) const {
    EvalWorkspace ws;
    double current, cost, menor;
    
    if (!sol.evaluated){
           current = sol.evaluate(prob, ws);
    }

    int bestI = -1;
    int bestJ = -1;
    do
    {
        current = sol.cost;  //current tem a nota CVaR oficial da solução atual, seja a original, seja a que a BL encontrou
        menor = current;
        bestI = -1;
        bestJ = -1;
        for (int i = 0; i < prob.p; i++){
            for (int j = prob.p; j < prob.n; j++){
                sol.swapPositions(i, j);
                cost = sol.evaluate(prob, ws);
                if (cost < menor){
                    menor = cost;
                    bestI = i;
                    bestJ = j;
                }
                sol.swapPositions(i, j); //desfaz a troca

        }
    }
    if(menor < current - 1e-6){
        sol.swapPositions(bestI, bestJ);
        sol.cost = menor;
        sol.evaluated = true;

    }
    else{
        sol.cost = current;
        sol.evaluated = true;
    }
    } while (menor < current - 1e-6); //se não, ótimo local alcançado

    
}

