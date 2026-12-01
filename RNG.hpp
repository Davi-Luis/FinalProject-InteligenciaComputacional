/*
 * ============================================================================
 * ARQUIVO: RNG.hpp
 * O QUE ELE É: Gerador de Números Aleatórios (Random Number Generator).
 * PARA QUE SERVE: Centraliza todos os sorteios do projeto usando o algoritmo
 * Mersenne Twister (mt19937), permitindo repetir experimentos usando uma seed.
 * ============================================================================
 */

#ifndef RNG_HPP
#define RNG_HPP

#include <random>
#include <vector>
#include <algorithm>

class RNG {
private:
    std::mt19937 gen; // Motor Mersenne Twister

public:
    // Cria o gerador já com uma semente inicial (padrão = 42)
    explicit RNG(unsigned int seed = 42) : gen(seed) {}

    // Permite trocar a semente a qualquer momento
    void setSeed(unsigned int seed) {
        gen.seed(seed);
    }

    // Sorteia um número INTEIRO entre minVal e maxVal (incluindo os dois)
    int randInt(int minVal, int maxVal) {
        std::uniform_int_distribution<int> dist(minVal, maxVal);
        return dist(gen);
    }

    // Sorteia um número DECIMAL (double) entre minVal e maxVal
    double randDouble(double minVal = 0.0, double maxVal = 1.0) {
        std::uniform_real_distribution<double> dist(minVal, maxVal);
        return dist(gen);
    }

    // Embaralha aleatoriamente os elementos de qualquer vector
    template <typename T>
    void shuffle(std::vector<T>& vec) {
        std::shuffle(vec.begin(), vec.end(), gen);
    }

    // Dá acesso direto ao motor caso alguém precise usar outra distribuição
    std::mt19937& engine() { return gen; }
};

#endif // RNG_HPP