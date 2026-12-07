/*
 * ============================================================================
 * ARQUIVO: Solution.hpp
 * O QUE ELE É: Representação de uma solução candidata e seu avaliador (CVaR).
 * PARA QUE SERVE: Guarda o vetor de nós (onde os p primeiros são hubs ativos),
 * o custo CVaR calculado, e fornece funções para trocar nós e avaliar a nota
 * (tanto da solução completa quanto de uma escolha parcial na construção).
 * ============================================================================
 */

#ifndef SOLUTION_HPP
#define SOLUTION_HPP

#include "Problem.hpp"
#include <vector>
#include <limits>

// Espaço de trabalho temporário reutilizável.
// Serve para não criar e destruir vetores toda hora dentro da busca local.
struct EvalWorkspace {
    std::vector<double> d;             // Menor custo de um hub k até qualquer nó j (tamanho até p * n)
    std::vector<double> scenarioCosts; // Custo total de cada cenário (tamanho numScenarios)

    void ensureSize(int kHubs, int n, int numScenarios) {
        if (static_cast<int>(d.size()) < kHubs * n) d.resize(kHubs * n);
        if (static_cast<int>(scenarioCosts.size()) < numScenarios) scenarioCosts.resize(numScenarios);
    }
};

struct Solution {
    // Representação do artigo (Seção 3.1):
    // - nodes[0 .. p-1] : são os p HUBS ATIVOS (guardados de 0 a n-1)
    // - nodes[p .. n-1] : são as cidades NÃO-HUBS (inativas)
    std::vector<int> nodes;

    double cost = std::numeric_limits<double>::infinity(); // Nota oficial (CVaR_beta)
    bool evaluated = false; // Indica se "cost" está atualizado com o vetor "nodes" atual

    Solution() = default;
    explicit Solution(int n);

    // Avalia usando apenas os primeiros kHubs elementos de nodes[0 .. kHubs-1].
    // NÃO altera cost nem evaluated (ideal para testar candidatos na construção).
    double evaluatePartial(const Problem& prob, int kHubs, EvalWorkspace& ws) const; 

    // Avalia a solução completa (prob.p hubs) e salva o resultado em cost/evaluated
    double evaluate(const Problem& prob);
    double evaluate(const Problem& prob, EvalWorkspace& ws); 

    // Troca dois elementos de posição no vetor nodes (ex: um hub por um não-hub)
    inline void swapPositions(int posA, int posB) {
        int tmp = nodes[posA];
        nodes[posA] = nodes[posB];
        nodes[posB] = tmp;
        evaluated = false; // Como mexemos nos hubs, a nota antiga não vale mais
    }

    // Confere se todos os n nós estão presentes sem repetição
    bool isValid(int n) const;

    // Devolve os p hubs ativos ordenados e numerados de 1 até n (igual às tabelas do artigo)
    std::vector<int> getActiveHubs1Based(int p) const;

    // Imprime o CVaR e os hubs ativos na tela
    void print(int p) const;
};

#endif // SOLUTION_HPP