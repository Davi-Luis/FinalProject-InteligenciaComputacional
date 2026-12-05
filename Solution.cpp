/*
 * ============================================================================
 * ARQUIVO: Solution.cpp
 * O QUE ELE É: Implementação da avaliação de soluções (Floyd-Warshall + CVaR).
 * PARA QUE SERVE: Dado um conjunto de kHubs nos primeiros índices de "nodes",
 * calcula o menor custo de roteamento em cada cenário e depois o CVaR_beta.
 * ============================================================================
 */

#include "Solution.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numeric>
#include <stdexcept>

using namespace std;

// Construtor: cria o vetor [0, 1, 2, ..., n-1]
Solution::Solution(int n)
    : nodes(n), cost(numeric_limits<double>::infinity()), evaluated(false) {
    iota(nodes.begin(), nodes.end(), 0);
}

// Avalia apenas os primeiros kHubs elementos de nodes[0 .. kHubs-1], sem mudar cost/evaluated
double Solution::evaluatePartial(const Problem& prob, int kHubs, EvalWorkspace& ws) const {
    const int n = prob.n;
    const int M = prob.numScenarios;
    const double alpha = prob.alpha;
    const double beta = prob.beta;
    constexpr double INF = numeric_limits<double>::infinity();

    if (kHubs <= 0 || kHubs > n) {
        throw invalid_argument("kHubs invalido em evaluatePartial.");
    }

    ws.ensureSize(kHubs, n, M);
    double* d = ws.d.data();
    double* scenCosts = ws.scenarioCosts.data();

    for (int s = 0; s < M; ++s) {
        const double* c_s = prob.costMatrix(s);
        const double* w_s = prob.demandMatrix(s);

        // ETAPA 1 (Algoritmo 1): menor caminho de cada hub k até cada nó j via 1 hub m
        for (int k = 0; k < kHubs; ++k) {
            const int hk = nodes[k];
            const double* c_hk = c_s + hk * n;
            double* d_k = d + k * n;

            fill(d_k, d_k + n, INF);

            for (int m = 0; m < kHubs; ++m) {
                const int hm = nodes[m];
                const double interHub = alpha * c_hk[hm];
                const double* c_hm = c_s + hm * n;

                for (int j = 0; j < n; ++j) {
                    double val = interHub + c_hm[j];
                    if (val < d_k[j]) {
                        d_k[j] = val;
                    }
                }
            }
        }

        // ETAPA 2 (Algoritmo 1): menor custo entre cada par (i, j) passando por um hub k
        double totalCost = 0.0;
        for (int i = 0; i < n; ++i) {
            const double* c_i = c_s + i * n;
            const double* w_i = w_s + i * n;

            for (int j = 0; j < n; ++j) {
                const double dem = w_i[j];
                if (dem == 0.0) continue;

                double best = INF;
                for (int k = 0; k < kHubs; ++k) {
                    const int hk = nodes[k];
                    double val = c_i[hk] + d[k * n + j];
                    if (val < best) {
                        best = val;
                    }
                }
                totalCost += best * dem;
            }
        }
        scenCosts[s] = totalCost;
    }

    // ETAPA 3: Cálculo exato do CVaR_beta (Seção 3.1 do artigo)
    sort(scenCosts, scenCosts + M);

    int k_beta = static_cast<int>(ceil(beta * M - 1e-12));
    if (k_beta < 1) k_beta = 1;
    if (k_beta > M) k_beta = M;

    const double pk = 1.0 / static_cast<double>(M);
    const double sum_pk = static_cast<double>(k_beta) * pk;
    double tailDiff = sum_pk - beta;
    if (tailDiff < 0.0) tailDiff = 0.0;

    double cvarSum = tailDiff * scenCosts[k_beta - 1];
    for (int k = k_beta; k < M; ++k) {
        cvarSum += pk * scenCosts[k];
    }

    return cvarSum / (1.0 - beta);
}

// Versão simples (cria workspace na hora)
double Solution::evaluate(const Problem& prob) {
    EvalWorkspace ws;
    return evaluate(prob, ws);
}

// Avalia com prob.p hubs e salva oficialmente em cost e evaluated
double Solution::evaluate(const Problem& prob, EvalWorkspace& ws) {
    cost = evaluatePartial(prob, prob.p, ws);
    evaluated = true;
    return cost;
}

bool Solution::isValid(int n) const {
    if (static_cast<int>(nodes.size()) != n) return false;
    vector<bool> seen(n, false);
    for (int x : nodes) {
        if (x < 0 || x >= n || seen[x]) return false;
        seen[x] = true;
    }
    return true;
}

vector<int> Solution::getActiveHubs1Based(int p) const {
    vector<int> hubs(nodes.begin(), nodes.begin() + p);
    sort(hubs.begin(), hubs.end());
    for (int& h : hubs) h += 1;
    return hubs;
}

void Solution::print(int p) const {
    auto hubs = getActiveHubs1Based(p);
    cout << "CVaR: " << cost << " | Hubs: [";
    for (size_t i = 0; i < hubs.size(); ++i) {
        cout << hubs[i] << (i + 1 < hubs.size() ? ", " : "");
    }
    cout << "]\n";
}