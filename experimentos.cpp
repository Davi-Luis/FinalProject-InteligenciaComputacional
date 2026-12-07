/*
 * ============================================================================
 * ARQUIVO: experimentos.cpp
 * O QUE ELE É: Executor da bateria oficial de testes (6 horas).
 * PARA QUE SERVE: Roda GRASP e IG com 10 sementes (1..10) em todas as instâncias 
 * selecionadas e grava tudo automaticamente no arquivo 'resultados.csv'.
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
    int n, cenarios, p;
    double alpha, beta;
};

int main() {
    // ------------------------------------------------------------------------
    // PARÂMETROS CALIBRADOS
    // ------------------------------------------------------------------------
    const double BEST_ALPHA_RCL = 0.1; // Vencedor da calibração
    const int    BEST_D         = 3;   // Vencedor da calibração
    const int    MAX_ITER_GRASP = 30;

    vector<Instancia> instâncias;

    // 1. CAB (64 instâncias)
    vector<string> cabFiles = {"CAB-Low10.txt", "CAB-High10.txt", "CAB-Low25.txt", "CAB-High25.txt",
                               "CAB-Low50.txt", "CAB-High50.txt", "CAB-Low100.txt", "CAB-High100.txt"};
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

    // 2. TR (Todas as 32 instâncias)
    vector<string> trFiles = {"TR-Low10.txt", "TR-High10.txt", "TR-Low25.txt", "TR-High25.txt", 
                              "TR-Low50.txt", "TR-High50.txt", "TR-Low100.txt", "TR-High100.txt"};
    vector<int> trCen = {10, 10, 25, 25, 50, 50, 100, 100};

    for (size_t f = 0; f < trFiles.size(); ++f) {
        string var = (trFiles[f].find("High") != string::npos) ? "High" : "Low";
        int m = trCen[f];
        for (int p : {6, 10}) {
            for (double b : {0.8, 0.9}) {
                string nome = "TR-" + var + "-" + to_string(m) + "-" + to_string(p) + "-0.9-" + (b == 0.8 ? "0.8" : "0.9");
                instâncias.push_back({nome, "instancias/" + trFiles[f], 81, m, p, 0.9, b});
            }
        }
    }

    ofstream csv("resultados.csv");
    csv << "Instancia;Metodo;Seed;CVaR;TempoSegundos\n";

    cout << "Iniciando bateria oficial: " << instâncias.size() << " instancias x 10 sementes.\n";

    for (size_t idx = 0; idx < instâncias.size(); ++idx) {
        const auto& inst = instâncias[idx];
        cout << "[" << idx + 1 << "/" << instâncias.size() << "] Executando " << inst.nome << "...\n";

        Problem prob;
        try {
            prob.loadFromFile(inst.arquivo, inst.n, inst.cenarios, inst.p, inst.alpha, inst.beta);
        } catch (...) { cerr << "Erro ao carregar " << inst.nome << endl; continue; }

        for (unsigned int s = 1; s <= 10; ++s) {
            // --- GRASP ---
            {
                IteratedGreedy ig(prob);
                ig.d = BEST_D;
                ig.computeStaticG(prob);
                RNG rng(s);
                auto t0 = chrono::steady_clock::now();
                Solution solGrasp = runGRASP(prob, rng, ig, MAX_ITER_GRASP, BEST_ALPHA_RCL, 0.0);
                auto t1 = chrono::steady_clock::now();
                csv << inst.nome << ";GRASP;" << s << ";" << solGrasp.cost << ";" 
                    << chrono::duration<double>(t1 - t0).count() << "\n";
            }
            // --- IG ---
            {
                RNG rng(s);
                IteratedGreedy ig(prob);
                ig.d = BEST_D;
                ig.computeStaticG(prob);
                EvalWorkspace ws;
                Solution initSol = ig.constructAdaptive(prob, rng, BEST_ALPHA_RCL);
                initSol.evaluate(prob, ws);
                ig.localSearch(prob, initSol);

                auto t0 = chrono::steady_clock::now();
                Solution solIg = ig.run(prob, rng, initSol);
                auto t1 = chrono::steady_clock::now();
                csv << inst.nome << ";IG;" << s << ";" << solIg.cost << ";" 
                    << chrono::duration<double>(t1 - t0).count() << "\n";
            }
        }
        csv.flush();
    }
    cout << "Finalizado! Resultados em 'resultados.csv'." << endl;
    return 0;
}

/*Como preparar para rodar:
Compilação: g++ -O3 -std=c++17 Problem.cpp Solution.cpp IteratedGreedy.cpp Grasp.cpp experimentos.cpp -o rodar_testes.exe
Garantia: Verifique se o nome das pastas de instâncias está correto (instancias/CAB-Low10.txt, etc.).
Execução: rodar_testes.exe*/