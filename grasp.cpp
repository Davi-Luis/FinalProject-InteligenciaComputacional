/*
 * ============================================================================
 * ARQUIVO: Grasp.cpp
 * O QUE ELE É: Implementação da metaheurística GRASP.
 * PARA QUE SERVE: Executa o laço multi-start (construção + busca local) e
 * devolve a melhor solução encontrada.
 * ============================================================================
 */

#include "Grasp.hpp"
#include <chrono>
#include <iostream>

using namespace std;

Solution runGRASP(const Problem& prob,
                  RNG& rng,
                  IteratedGreedy& ig,
                  int maxIter,
                  double alphaRcl,
                  double maxTimeSec) {
    // preparação (computeStaticG, EvalWorkspace, bestGlobal, relógio)
    ig.computeStaticG(prob);
    EvalWorkspace ws;
    Solution bestGlobal(prob.n), sol(prob.n);
    const auto startTime = chrono::steady_clock::now();                
    int i = 0;
    while (i < maxIter) {
  
         if (maxTimeSec > 0.0) {
            auto now = chrono::steady_clock::now();
            double elapsed = chrono::duration<double>(now - startTime).count();
            if (elapsed >= maxTimeSec) {
              break;
        }
    }
        sol = ig.constructAdaptive(prob, rng, alphaRcl); //constroi solução inicial
        sol.evaluate(prob, ws); //avalia
        ig.localSearch(prob, sol); //manda a solução pra busca local
        if (sol.cost < bestGlobal.cost){
            bestGlobal = sol;
        }
        i++;
    }            
    // retornar melhor solução encontrada
    return bestGlobal;
}