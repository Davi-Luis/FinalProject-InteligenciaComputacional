/*
 * ============================================================================
 * ARQUIVO: experimentos.cpp
 * O QUE ELE É: Executor da bateria oficial de testes.
 * PARA QUE SERVE: Roda GRASP e IG com 10 sementes (1..10) e grava tudo
 * automaticamente no arquivo 'resultados.csv' pronto para abrir no Excel.
 * ============================================================================
 */

#include <iostream>
#include <iomanip>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>

#include "Problem.hpp"
#include "Solution.hpp"
#include "RNG.hpp"
#include "IteratedGreedy.hpp"
#include "Grasp.hpp"

using namespace std;

struct Instancia {
    string nome;
    string arquivo;
    int n;
    int cenarios;
    int p;
    double alpha;
    double beta;
};

int main() {
    // ------------------------------------------------------------------------
    // PARÂMETROS CALIBRADOS (os que venceram na calibração):
    // ------------------------------------------------------------------------
    const double BEST_ALPHA_RCL = 0.1; //vencedor do GRASP
    const int    BEST_D         = 3;   //vencedor do IG
    const int    MAX_ITER_GRASP = 30;

    // Lista de todas as instâncias do experimento (64 CAB + 8 TR-10)
    vector<Instancia> instâncias;

    // 1. Gera as 64 instâncias do CAB
    vector<string> cabFiles = {"CAB-Low10.txt", "CAB-High10.txt",
                               "CAB-Low25.txt", "CAB-High25.txt",
                               "CAB-Low50.txt", "CAB-High50.txt",
                               "CAB-Low100.txt", "CAB-High100.txt"};
    vector<int> cabCen = {10, 10, 25, 25, 50, 50, 100, 100};

    for (size_t f = 0; f < cabFiles.size(); ++f) {
        string var = (cabFiles[f].find("High") != string::npos) ? "High" : "Low";
        int m = cabCen[f];
        for (int p : {3, 5}) {
            for (double a : {0.4, 0.8}) {
                for (double b : {0.8, 0.9}) {
                    string nome = "CAB-" + var + "-" + to_string(m) + "-" + to_string(p) +
                                  "-" + (a == 0.4 ? "0.4" : "0.8") + "-" + (b == 0.8 ? "0.8" : "0.9");
                    instâncias.push_back({nome, "instancias/" + cabFiles[f], 25, m, p, a, b});
                }
            }
        }
    }

    // 2. Gera as 8 instâncias do TR-10
    vector<string> trFiles = {"TR-Low10.txt", "TR-High10.txt"};
    for (size_t f = 0; f < trFiles.size(); ++f) {
        string var = (trFiles[f].find("High") != string::npos) ? "High" : "Low";
        for (int p : {6, 10}) {
            for (double b : {0.8, 0.9}) {
                string nome = "TR-" + var + "-10-" + to_string(p) + "-0.9-" + (b == 0.8 ? "0.8" : "0.9");
                instâncias.push_back({nome, "instancias/" + trFiles[f], 81, 10, p, 0.9, b});
            }
        }
    }

    // Abre arquivo CSV para escrita
    ofstream csv("resultados.csv");
    csv << fixed << setprecision(4);
    csv << "Instancia;Metodo;Seed;CVaR;TempoSegundos\n";

    cout << "Iniciando bateria oficial de experimentos (" << instâncias.size() << " instancias x 10 seeds)...\n";

    for (size_t idx = 0; idx < instâncias.size(); ++idx) {
        const auto& inst = instâncias[idx];
        cout << "[" << idx + 1 << "/" << instâncias.size() << "] Executando " << inst.nome << "...\n";

        Problem prob;
        try {
            prob.loadFromFile(inst.arquivo, inst.n, inst.cenarios, inst.p, inst.alpha, inst.beta);
        } catch (const exception& e) {
            cerr << "Pulando " << inst.nome << " (arquivo nao encontrado: " << inst.arquivo << ")\n";
            continue;
        }

        // 10 sementes (1 a 10)
        for (unsigned int s = 1; s <= 10; ++s) {
            // --- GRASP ---
            {
                RNG rng(s);
                IteratedGreedy ig(prob);
                auto t0 = chrono::steady_clock::now();
                Solution solGrasp = runGRASP(prob, rng, ig, MAX_ITER_GRASP, BEST_ALPHA_RCL, 0.0);
                auto t1 = chrono::steady_clock::now();
                double t = chrono::duration<double>(t1 - t0).count();

                csv << inst.nome << ";GRASP;" << s << ";" << solGrasp.cost << ";" << t << "\n";
            }

            // --- ITERATED GREEDY (IG) ---
            {
                RNG rng(s);
                IteratedGreedy ig(prob);
                ig.d = BEST_D;
                ig.maxTotalIter = 100;
                ig.maxIterNoImprove = 30;

                ig.computeStaticG(prob);
                EvalWorkspace ws;
                Solution initSol = ig.constructAdaptive(prob, rng, BEST_ALPHA_RCL);
                initSol.evaluate(prob, ws);
                ig.localSearch(prob, initSol);

                auto t0 = chrono::steady_clock::now();
                Solution solIg = ig.run(prob, rng, initSol);
                auto t1 = chrono::steady_clock::now();
                double t = chrono::duration<double>(t1 - t0).count();

                csv << inst.nome << ";IG;" << s << ";" << solIg.cost << ";" << t << "\n";
            }
        }
        csv.flush(); // Garante que salva no disco a cada instância
    }

    csv.close();
    cout << "\n=======================================================\n";
    cout << "EXPERIMENTOS CONCLUÍDOS. Os dados estao salvos em 'resultados.csv'.\n";
    cout << "=======================================================\n";

    return 0;
}