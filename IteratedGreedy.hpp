/*
 * ============================================================================
 * ARQUIVO: IteratedGreedy.hpp
 * O QUE ELE É: IG + construtivos + busca local + g(t) adaptativa.
 * PARA QUE SERVE: Sem workspace estendido, sem estado extra. g(t) adaptativa
 *                 é recalculada a cada mudança de H (d pequeno → custo aceitável).
 * ============================================================================
 */

#ifndef ITERATEDGREEDY_HPP
#define ITERATEDGREEDY_HPP

#include "Problem.hpp"
#include "Solution.hpp"
#include "RNG.hpp"

#include <vector>

struct IteratedGreedy {
    // Parâmetros
    int    d                = 2;      // nº de hubs destruídos por iteração
    int    maxTotalIter     = 500;
    int    maxIterNoImprove = 100;
    double alphaRcl         = 0.3;

    std::vector<double> g;       // g(t) estática

    // Buffers reutilizáveis (dimensionados no construtor)
    std::vector<double> best;    // n * n  — custo ótimo i→j com hubs atuais
    std::vector<double> d_hub;   // p * n  — menor custo hub k → destino j
    std::vector<double> d_t;     // n      — menor custo candidato t → destino j
    std::vector<double> gain;    // n      — g(t) adaptativa

    explicit IteratedGreedy(const Problem& prob) {
        best.assign (prob.n * prob.n, 0.0);
        d_hub.assign(prob.p * prob.n, 0.0);
        d_t.assign  (prob.n, 0.0);
        gain.assign (prob.n, 0.0);
    }

    void     computeStaticG(const Problem& prob);
    Solution constructGreedy(const Problem& prob) const;
    Solution constructRandomized(const Problem& prob, RNG& rng) const;


    Solution constructAdaptive(const Problem& prob, RNG& rng, double alphaRcl);

    void     localSearch(const Problem& prob, Solution& sol) const;
    void computeAdaptiveG(const Problem& prob, const Solution& sol, int p_used,
                        std::vector<double>& gainOut);
    Solution run(const Problem& prob, RNG& rng, const Solution& initSol);
};

#endif