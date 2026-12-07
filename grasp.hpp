/*
 * ============================================================================
 * ARQUIVO: Grasp.hpp
 * O QUE ELE É: Cabeçalho da metaheurística GRASP.
 * PARA QUE SERVE: Declara a função principal do GRASP para ser usada no main.
 * ============================================================================
 */

#ifndef GRASP_HPP
#define GRASP_HPP

#include "Problem.hpp"
#include "Solution.hpp"
#include "RNG.hpp"
#include "IteratedGreedy.hpp"

Solution runGRASP(const Problem& prob,
                  RNG& rng,
                  IteratedGreedy& ig,
                  int maxIter,
                  double alphaRcl,
                  double maxTimeSec = 0.0);

#endif // GRASP_HPP