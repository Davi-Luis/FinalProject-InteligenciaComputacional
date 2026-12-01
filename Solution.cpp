/*
 * ============================================================================
 * ARQUIVO: Solution.cpp
 * O QUE ELE É: Implementação da avaliação de soluções (Floyd-Warshall + CVaR).
 * PARA QUE SERVE: Dado um conjunto fixo de p hubs em "nodes[0..p-1]", calcula
 * o custo mínimo de roteamento em cada cenário e depois calcula o CVaR_beta.
 * ============================================================================
 */

#include "Solution.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numeric>

using namespace std;

// Construtor: cria o vetor [0, 1, 2, ..., n-1]
Solution::Solution(int n)
    : nodes(n), cost(numeric_limits<double>::infinity()), evaluated(false) {
    iota(nodes.begin(), nodes.end(), 0);
}

// Versão simples (cria um workspace temporário na hora)
double Solution::evaluate(const Problem& prob) {
    EvalWorkspace ws;
    return evaluate(prob, ws);
}

// Versão rápida (reutiliza memória de ws — ideal para usar dentro da busca local)
double Solution::evaluate(const Problem& prob, EvalWorkspace& ws) {
    const int n = prob.n;
    const int p = prob.p;
    const int M = prob.numScenarios;
    const double alpha = prob.alpha;
    const double beta = prob.beta;
    constexpr double INF = numeric_limits<double>::infinity();

    ws.ensureSize(p, n, M);
    double* d = ws.d.data();
    double* scenCosts = ws.scenarioCosts.data();

    // Para cada cenário s, descobrimos o custo total usando os p hubs atuais
    for (int s = 0; s < M; ++s) {
        const double* c_s = prob.costMatrix(s);
        const double* w_s = prob.demandMatrix(s);

        // --------------------------------------------------------------------
        // ETAPA 1 (Algoritmo 1): Menor caminho de um hub k até um destino j,
        // passando por no máximo um hub intermediário m (trecho: hub k -> hub m -> j).
        // Quando m == k, o trecho entre hubs custa 0 (equivale a usar só 1 hub).
        // --------------------------------------------------------------------
        for (int k = 0; k < p; ++k) {
            const int hk = nodes[k]; // ID real do hub k
            const double* c_hk = c_s + hk * n;
            double* d_k = d + k * n;

            fill(d_k, d_k + n, INF);

            for (int m = 0; m < p; ++m) {
                const int hm = nodes[m]; // ID real do hub m
                const double interHub = alpha * c_hk[hm]; // Custo com desconto entre hubs
                const double* c_hm = c_s + hm * n;

                for (int j = 0; j < n; ++j) {
                    double val = interHub + c_hm[j];
                    if (val < d_k[j]) {
                        d_k[j] = val;
                    }
                }
            }
        }

        // --------------------------------------------------------------------
        // ETAPA 2 (Algoritmo 1): Menor custo entre cada origem i e destino j,
        // testando por qual primeiro hub k vale a pena entrar (i -> hub k -> ... -> j).
        // --------------------------------------------------------------------
        double totalCost = 0.0;
        for (int i = 0; i < n; ++i) {
            const double* c_i = c_s + i * n;
            const double* w_i = w_s + i * n;

            for (int j = 0; j < n; ++j) {
                const double dem = w_i[j];
                if (dem == 0.0) continue; // Se não há carga de i para j, pula direto

                double best = INF;
                for (int k = 0; k < p; ++k) {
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

    // ------------------------------------------------------------------------
    // ETAPA 3: Cálculo exato do CVaR_beta (Seção 3.1 do artigo)
    // Ordenamos os custos dos M cenários do menor para o maior e calculamos
    // a média ponderada dos piores cenários acima do corte beta.
    // ------------------------------------------------------------------------
    sort(scenCosts, scenCosts + M);

    // Subtraímos 1e-12 para evitar erro de precisão do double (ex: 0.8 * 10 = 8.000000000000002)
    int k_beta = static_cast<int>(ceil(beta * M - 1e-12));
    if (k_beta < 1) k_beta = 1;
    if (k_beta > M) k_beta = M;

    const double pk = 1.0 / static_cast<double>(M); // Cenários equiprováveis (1 / M)
    const double sum_pk = static_cast<double>(k_beta) * pk;
    double tailDiff = sum_pk - beta;
    if (tailDiff < 0.0) tailDiff = 0.0;

    double cvarSum = tailDiff * scenCosts[k_beta - 1];
    for (int k = k_beta; k < M; ++k) {
        cvarSum += pk * scenCosts[k];
    }

    cost = cvarSum / (1.0 - beta);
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
    for (int& h : hubs) h += 1; // Converte de 0-based para 1-based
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