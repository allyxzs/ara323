// | Convolução linear, circular e o teorema da convolução.
#pragma once

#include "complex.h"

namespace ara323 {

// Convolução linear: (a * b)[k] = sum_j a[j] b[k-j].
// Comprimento: len(a) + len(b) - 1.
Signal convolveLinear(const Signal& a, const Signal& b);

// Convolução circular (mesmo comprimento N):
// (a ⊛ b)[k] = sum_j a[j] b[(k-j) mod N].
Signal convolveCircular(const Signal& a, const Signal& b);

// Erro máximo entre a convolução linear calculada diretamente
// e a obtida pelo teorema da convolução (FFT do produto das
// FFTs, com zero-padding para N potência de 2).
double convolutionTheoremError(const Signal& a, const Signal& b);

}  // namespace ara323
