/*
 * ============================================================================
 * ARQUIVO: Problem.hpp
 * O QUE ELE É: Definição dos dados da instância do problema UMApHMP-CVaR.
 * PARA QUE SERVE: Guarda as dimensões (n, p, cenários), parâmetros (alpha,
 * beta) e as matrizes de custo e demanda lidas do arquivo.
 * ============================================================================
 */

#ifndef PROBLEM_HPP
#define PROBLEM_HPP

#include <string>
#include <vector>

struct Problem {
    int n = 0;            // Número de cidades/nós (25 no CAB, 81 no TR)
    int numScenarios = 0; // Quantidade de cenários (10, 25, 50 ou 100)
    int p = 0;            // Quantidade exata de hubs a serem abertos
    double alpha = 0.0;   // Desconto no transporte entre dois hubs (0 < alpha < 1)
    double beta = 0.0;    // Nível de risco do CVaR (ex: 0.8 ou 0.9)

    // Matrizes guardadas de forma contínua na memória para maior velocidade:
    // Posição da célula (i, j) no cenário s = (s * n + i) * n + j
    std::vector<double> c; // Custos unitários de transporte
    std::vector<double> w; // Demandas entre as cidades

    // Lê os cenários do arquivo .txt do GitHub (que vem sem cabeçalho)
    void loadFromFile(const std::string& filepath,
                      int nNodes,
                      int nScenarios,
                      int nHubs,
                      double discountAlpha,
                      double riskBeta);

    // Consultas diretas de custo e demanda no cenário s, de i para j
    inline double getCost(int s, int i, int j) const {
        return c[(static_cast<size_t>(s) * n + i) * n + j];
    }

    inline double getDemand(int s, int i, int j) const {
        return w[(static_cast<size_t>(s) * n + i) * n + j];
    }

    // Ponteiros para o início da matriz do cenário s (usados no avaliador)
    inline const double* costMatrix(int s) const {
        return c.data() + static_cast<size_t>(s) * n * n;
    }

    inline const double* demandMatrix(int s) const {
        return w.data() + static_cast<size_t>(s) * n * n;
    }
};

#endif // PROBLEM_HPP