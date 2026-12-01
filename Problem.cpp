/*
 * ============================================================================
 * ARQUIVO: Problem.cpp
 * O QUE ELE É: Implementação do leitor de instâncias.
 * PARA QUE SERVE: Abre o arquivo .txt da instância e carrega as matrizes
 * alternadas de custo e demanda de cada cenário.
 * ============================================================================
 */

#include "Problem.hpp"
#include <fstream>
#include <stdexcept>
#include <iostream>

using namespace std;

void Problem::loadFromFile(const string& filepath,
                           int nNodes,
                           int nScenarios,
                           int nHubs,
                           double discountAlpha,
                           double riskBeta) {
    if (nNodes <= 0 || nScenarios <= 0 || nHubs <= 0 || nHubs >= nNodes) {
        throw invalid_argument("Parametros invalidos de dimensao ou numero de hubs.");
    }
    if (discountAlpha <= 0.0 || discountAlpha >= 1.0) {
        throw invalid_argument("Alpha deve estar entre 0 e 1.");
    }
    if (riskBeta < 0.0 || riskBeta >= 1.0) {
        throw invalid_argument("Beta deve estar em [0, 1).");
    }

    ifstream file(filepath);
    if (!file.is_open()) {
        throw runtime_error("Erro ao abrir arquivo da instancia: " + filepath);
    }

    n = nNodes;
    numScenarios = nScenarios;
    p = nHubs;
    alpha = discountAlpha;
    beta = riskBeta;

    size_t matrixSize = static_cast<size_t>(n) * n;
    size_t totalSize = static_cast<size_t>(numScenarios) * matrixSize;
    c.assign(totalSize, 0.0);
    w.assign(totalSize, 0.0);

    // Lê cada cenário: primeiro n*n custos (c), depois n*n demandas (w)
    for (int s = 0; s < numScenarios; ++s) {
        size_t offset = static_cast<size_t>(s) * matrixSize;

        for (size_t idx = 0; idx < matrixSize; ++idx) {
            if (!(file >> c[offset + idx])) {
                throw runtime_error("Arquivo terminou antes do esperado nos custos do cenario " + to_string(s));
            }
        }
        for (size_t idx = 0; idx < matrixSize; ++idx) {
            if (!(file >> w[offset + idx])) {
                throw runtime_error("Arquivo terminou antes do esperado nas demandas do cenario " + to_string(s));
            }
        }
    }

    double extra = 0.0;
    if (file >> extra) {
        cerr << "[AVISO] O arquivo '" << filepath
             << "' ainda tem dados nao lidos. Confira n=" << n
             << " e numScenarios=" << numScenarios << ".\n";
    }
}