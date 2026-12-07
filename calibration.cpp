/*
 * ============================================================================
 * ARQUIVO: calibracao.cpp
 * O QUE ELE É: Calibração automática dos parâmetros do GRASP e do IG.
 * PARA QUE SERVE: Roda em 20% das instâncias (14 instâncias estratificadas)
 * testando diferentes configurações e exibe qual foi o melhor parâmetro.
 *
 * COMO COMPILAR:
 *   Windows: g++ -O3 -std=c++17 Problem.cpp Solution.cpp IteratedGreedy.cpp Grasp.cpp calibracao.cpp -o calibrar.exe
 *   Linux:   g++ -O3 -std=c++17 Problem.cpp Solution.cpp IteratedGreedy.cpp Grasp.cpp calibracao.cpp -o calibrar
 *
 * COMO RODAR:
 *   calibrar.exe
 * ============================================================================
 */

#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <chrono>

#include "Problem.hpp"
#include "Solution.hpp"
#include "RNG.hpp"
#include "IteratedGreedy.hpp"
#include "Grasp.hpp"

using namespace std;

// Estrutura que guarda a configuração de cada instância de calibração
struct InstanciaTreino {
    string nome;
    string arquivo;
    int n;
    int cenarios;
    int p;
    double alpha;
    double beta;
};

int main() {
    cout << fixed << setprecision(2);

    // As 14 instâncias de calibração (20% do total de 72), marcadas com (*) no artigo
    vector<InstanciaTreino> treino = {
        // --- 4 do CAB-10 (Tabela 1 do artigo) ---
        {"CAB-High-10-3-0.4-0.8*", "instancias/CAB-High10.txt", 25, 10, 3, 0.4, 0.8},
        {"CAB-High-10-5-0.4-0.9*", "instancias/CAB-High10.txt", 25, 10, 5, 0.4, 0.9},
        {"CAB-Low-10-3-0.8-0.8*",  "instancias/CAB-Low10.txt",  25, 10, 3, 0.8, 0.8},
        {"CAB-Low-10-5-0.8-0.9*",  "instancias/CAB-Low10.txt",  25, 10, 5, 0.8, 0.9},

        // --- 8 do CAB-25, 50, 100 (Tabela 2 do artigo) ---
        {"CAB-High-25-3-0.8-0.9*", "instancias/CAB-High25.txt", 25, 25, 3, 0.8, 0.9},
        {"CAB-High-25-5-0.8-0.8*", "instancias/CAB-High25.txt", 25, 25, 5, 0.8, 0.8},
        {"CAB-Low-25-3-0.4-0.9*",  "instancias/CAB-Low25.txt",  25, 25, 3, 0.4, 0.9},
        {"CAB-Low-25-5-0.4-0.8*",  "instancias/CAB-Low25.txt",  25, 25, 5, 0.4, 0.8},

        {"CAB-High-50-3-0.8-0.8*", "instancias/CAB-High50.txt", 25, 50, 3, 0.8, 0.8},
        {"CAB-High-50-5-0.8-0.9*", "instancias/CAB-High50.txt", 25, 50, 5, 0.8, 0.9},
        {"CAB-Low-50-3-0.4-0.8*",  "instancias/CAB-Low50.txt",  25, 50, 3, 0.4, 0.8},
        {"CAB-Low-50-5-0.4-0.9*",  "instancias/CAB-Low50.txt",  25, 50, 5, 0.4, 0.9},

        // --- 2 do TR-10 (Tabela 3 do artigo) ---
        {"TR-High-10-10-0.9-0.9*", "instancias/TR-High10.txt",  81, 10, 10, 0.9, 0.9},
        {"TR-Low-10-6-0.9-0.8*",   "instancias/TR-Low10.txt",   81, 10,  6, 0.9, 0.8}
    };

    vector<unsigned int> seeds = {1, 2, 3}; // 3 sementes para cada teste de calibração

    cout << "========================================================================\n";
    cout << "   CALIBRACAO DE PARAMETROS (20% DAS INSTANCIAS = 14 CASOS DE TREINO)   \n";
    cout << "========================================================================\n\n";

    // ------------------------------------------------------------------------
    // PARTE 1: CALIBRAÇÃO DO GRASP (testando alphaRcl in {0.1, 0.2, 0.3})
    // ------------------------------------------------------------------------
    cout << ">>> Iniciando Calibracao do GRASP (maxIter = 30)...\n";
    vector<double> testAlphas = {0.1, 0.2, 0.3};

    double bestGraspScore = 1e30;
    double bestAlphaWin = 0.2;

    for (double alphaCandidate : testAlphas) {
        double somaCusto = 0.0;
        double somaTempo = 0.0;
        int totalTestes = 0;

        for (const auto& inst : treino) {
            Problem prob;
            prob.loadFromFile(inst.arquivo, inst.n, inst.cenarios, inst.p, inst.alpha, inst.beta);

            for (unsigned int s : seeds) {
                RNG rng(s);
                IteratedGreedy ig(prob);

                auto t0 = chrono::steady_clock::now();
                Solution sol = runGRASP(prob, rng, ig, 30, alphaCandidate, 0.0);
                auto t1 = chrono::steady_clock::now();

                somaCusto += sol.cost;
                somaTempo += chrono::duration<double>(t1 - t0).count();
                totalTestes++;
            }
        }

        double mediaCusto = somaCusto / totalTestes;
        double mediaTempo = somaTempo / totalTestes;

        cout << "  [GRASP] alphaRcl = " << alphaCandidate
             << " | Custo Medio: " << scientific << mediaCusto << defaultfloat
             << " | Tempo Medio: " << fixed << mediaTempo << "s\n";

        if (mediaCusto < bestGraspScore) {
            bestGraspScore = mediaCusto;
            bestAlphaWin = alphaCandidate;
        }
    }

    cout << "\n>>> [RESULTADO GRASP] Melhor parametro: alphaRcl = " << bestAlphaWin << "\n\n";

    // ------------------------------------------------------------------------
    // PARTE 2: CALIBRAÇÃO DO IG (testando d in {2, 3, 4})
    // ------------------------------------------------------------------------
    cout << ">>> Iniciando Calibracao do Iterated Greedy...\n";
    vector<int> testD = {2, 3, 4};

    double bestIgScore = 1e30;
    int bestDWin = 2;

    for (int dCandidate : testD) {
        double somaCusto = 0.0;
        double somaTempo = 0.0;
        int totalTestes = 0;

        for (const auto& inst : treino) {
            Problem prob;
            prob.loadFromFile(inst.arquivo, inst.n, inst.cenarios, inst.p, inst.alpha, inst.beta);

            for (unsigned int s : seeds) {
                RNG rng(s);
                IteratedGreedy ig(prob);
                ig.d = dCandidate; // Configura o d do teste
                ig.maxTotalIter = 100;
                ig.maxIterNoImprove = 30;

                ig.computeStaticG(prob);
                EvalWorkspace ws;
                Solution initSol = ig.constructAdaptive(prob, rng, 0.2);
                initSol.evaluate(prob, ws);
                ig.localSearch(prob, initSol);

                auto t0 = chrono::steady_clock::now();
                Solution sol = ig.run(prob, rng, initSol);
                auto t1 = chrono::steady_clock::now();

                somaCusto += sol.cost;
                somaTempo += chrono::duration<double>(t1 - t0).count();
                totalTestes++;
            }
        }

        double mediaCusto = somaCusto / totalTestes;
        double mediaTempo = somaTempo / totalTestes;

        cout << "  [IG] d = " << dCandidate
             << " | Custo Medio: " << scientific << mediaCusto << defaultfloat
             << " | Tempo Medio: " << fixed << mediaTempo << "s\n";

        if (mediaCusto < bestIgScore) {
            bestIgScore = mediaCusto;
            bestDWin = dCandidate;
        }
    }

    cout << "\n>>> [RESULTADO IG] Melhor parametro: d = " << bestDWin << "\n\n";
    cout << "========================================================================\n";
    cout << "Calibracao concluida com sucesso! Use esses valores no relatorio e nos testes.\n";
    cout << "========================================================================\n";

    return 0;
}