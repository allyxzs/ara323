// | Série de Fourier de ondas periódicas de período 2 pi.
//
// As ondas são definidas em [-pi, pi] e estendidas por
// periodicidade. Os coeficientes têm fórmula fechada para
// quadrada, serra e triângulo, e também podem ser calculados
// por integração numérica (Simpson) — os dois caminhos são
// conferidos nos testes.
#pragma once

#include <string>
#include <vector>

namespace ara323 {

enum class Wave { Square, Sawtooth, Triangle };

std::string waveName(Wave w);
bool parseWave(const std::string& s, Wave& out);

// Valor da onda em t (qualquer t real, por periodicidade).
double waveValue(Wave w, double t);

// Coeficiente a_n (cosseno) por fórmula fechada.
double coefA(Wave w, int n);

// Coeficiente b_n (seno) por fórmula fechada.
double coefB(Wave w, int n);

// Coeficientes por integração numérica (Simpson, [-pi, pi]).
double coefANumeric(Wave w, int n, int intervals = 2000);
double coefBNumeric(Wave w, int n, int intervals = 2000);

// Soma parcial com N harmônicos (N termos da série, contando
// só os harmônicos com coeficiente não nulo, em ordem crescente
// de n): a0/2 + sum dos termos. Para a quadrada, N=5 soma
// k=1,3,5,7,9; para a serra, N=5 soma n=1..5.
double partialSum(Wave w, int harmonics, double t);

// Maior valor da soma parcial com N harmônicos no intervalo
// (0, tMax], varrendo de passo em passo (para o overshoot
// de Gibbs, que fica perto da descontinuidade).
double maxPartialSum(Wave w, int harmonics, double tMax, double step);

}  // namespace ara323
