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
    const double BEST_ALPHA_RCL = 0.1;
    const int    BEST_D         = 3;
    const int    MAX_ITER_GRASP = 30;

    vector<Instancia> instancias = {
        {"TR-High-10-6-0.9-0.8",  "instancias/TR-High10.txt", 81, 10,  6, 0.9, 0.8},
        {"TR-High-10-6-0.9-0.9",  "instancias/TR-High10.txt", 81, 10,  6, 0.9, 0.9},
        {"TR-Low-10-10-0.9-0.8",  "instancias/TR-Low10.txt",  81, 10, 10, 0.9, 0.8},
        {"TR-Low-10-10-0.9-0.9",  "instancias/TR-Low10.txt",  81, 10, 10, 0.9, 0.9},
        {"TR-High-10-10-0.9-0.8", "instancias/TR-High10.txt", 81, 10, 10, 0.9, 0.8},
        {"TR-High-10-10-0.9-0.9", "instancias/TR-High10.txt", 81, 10, 10, 0.9, 0.9}
    };

    ofstream csv("resultados_tr10_extra.csv");
    csv << fixed << setprecision(4);
    csv << "Instancia;Metodo;Seed;CVaR;TempoSegundos\n";

    // Laço das sementes por fora: todas as 6 instâncias avançam juntas
    for (unsigned int s = 4; s <= 10; ++s) {
        cout << "=== Iniciando Seed " << s << " ===\n";
        for (size_t idx = 0; idx < instancias.size(); ++idx) {
            const auto& inst = instancias[idx];
            cout << "  [Seed " << s << " | " << idx + 1 << "/6] " << inst.nome << "...\n";

            Problem prob;
            try {
                prob.loadFromFile(inst.arquivo, inst.n, inst.cenarios, inst.p, inst.alpha, inst.beta);
            } catch (const exception& e) {
                cerr << "Erro ao carregar " << inst.nome << ": " << e.what() << endl;
                continue;
            }

            // GRASP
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
                csv.flush();
            }

            // IG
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
                csv.flush();
            }
        }
    }
    return 0;
}