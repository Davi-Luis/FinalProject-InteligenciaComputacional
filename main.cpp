/*
 * ============================================================================
 * ARQUIVO: main.cpp
 * O QUE ELE É: Executor principal do programa.
 * PARA QUE SERVE: Lê os parâmetros de entrada, carrega a instância, inicializa
 * o RNG, mede o tempo e chama a metaheurística implementada pelo grupo.
 *
 * COMO COMPILAR:
 *   Windows: g++ -O3 -std=c++17 *.cpp -o programa.exe
 *   Linux:   g++ -O3 -std=c++17 *.cpp -o programa
 *
 * TESTE DA FUNÇÃO OBJETIVO (sem metaheurística):
 *   programa.exe CAB-High10.txt 25 10 3 0.4 0.8 1 eval 2 12 21
 * ============================================================================
 */

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <chrono>
#include <stdexcept>

#include "RNG.hpp"
#include "Problem.hpp"
#include "Solution.hpp"
#include "Grasp.hpp"
#include "IteratedGreedy.hpp"

using namespace std;

int main(int argc, char* argv[]) {
    try {
        cout << fixed << setprecision(4);

        if (argc < 9) {
            cout << "Uso: " << argv[0]
                 << " <arquivo> <n> <numCenarios> <p> <alpha> <beta> <seed> <metodo>\n"
                 << "Metodos: eval <h1..hp> | grasp | ig\n";
            return 1;
        }

        // 1. Leitura dos parâmetros
        string filepath   = string("instancias/") + argv[1];
        int n             = stoi(argv[2]);
        int numScenarios  = stoi(argv[3]);
        int p             = stoi(argv[4]);
        double alpha      = stod(argv[5]);
        double beta       = stod(argv[6]);
        unsigned int seed = static_cast<unsigned int>(stoul(argv[7]));
        string metodo     = argv[8];

        // 2. Carrega instância e inicializa estruturas base
        Problem prob;
        prob.loadFromFile(filepath, n, numScenarios, p, alpha, beta);

        RNG rng(seed);
        EvalWorkspace ws;
        Solution bestSol(n);

        auto startTime = chrono::steady_clock::now();

        // 3. Seleção do modo de execução
        if (metodo == "eval") {
            // Modo apenas para testar o avaliador passando hubs manualmente (1-based)
            if (argc < 9 + p) {
                throw runtime_error("Modo 'eval' exige os " + to_string(p) + " hubs apos 'eval'.");
            }
            vector<bool> isHub(n, false);
            int pos = 0;
            for (int i = 0; i < p; ++i) {
                int h = stoi(argv[9 + i]) - 1;
                if (h < 0 || h >= n || isHub[h]) {
                    throw runtime_error("Hub invalido ou repetido.");
                }
                isHub[h] = true;
                bestSol.nodes[pos++] = h;
            }
            for (int i = 0; i < n; ++i) {
                if (!isHub[i]) bestSol.nodes[pos++] = i;
            }
            bestSol.evaluate(prob, ws);
        }
        else if (metodo == "grasp") {
            
           //parametros: Pode passar na linha de comando se quiser (argv[9] e argv[10]),
            // ou deixar valores padrão se não forem passados:
            int maxIterGrasp = (argc >= 10) ? stoi(argv[9]) : 50;        // 50 rodadas
            double alphaRcl  = (argc >= 11) ? stod(argv[10]) : 0.2;      // alpha = 0.2
            double maxTimeSec = (argc >= 12) ? stod(argv[11]) : 0.0;     // 0.0 = sem limite de tempo

            IteratedGreedy ig(prob);
            bestSol = runGRASP(prob, rng, ig, maxIterGrasp, alphaRcl, maxTimeSec);
        }
        else if (metodo == "ig") {
            IteratedGreedy ig(prob);
            ig.computeStaticG(prob);

            //gera a solução inicial com a construção adaptativa:
            Solution initSol = ig.constructAdaptive(prob, rng, 0.2);
            initSol.evaluate(prob, ws);
            ig.localSearch(prob, initSol);

            // Roda o ig:
            bestSol = ig.run(prob, rng, initSol);
        }
        else {
            throw runtime_error("Metodo desconhecido: " + metodo);
        }

        auto endTime = chrono::steady_clock::now();
        double elapsedSec = chrono::duration<double>(endTime - startTime).count();

        // 4. Impressão do resultado
        cout << "Instancia: " << filepath
             << " | Metodo: " << metodo
             << " | Seed: " << seed
             << " | Tempo(s): " << elapsedSec << "\n";
        bestSol.print(prob.p);

    } catch (const exception& e) {
        cerr << "Erro: " << e.what() << "\n";
        return 1;
    }

    return 0;
}