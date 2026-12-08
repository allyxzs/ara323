// | Filtros no domínio da frequência e no tempo.
//
// O passa-baixas e o passa-altas ideais zeram os bins fora da
// faixa no espectro (FFT quando N é potência de 2, DFT caso
// contrário) e voltam ao tempo. A resposta de Butterworth é
// uma função pura, usada para calcular atenuações.
#pragma once

#include "complex.h"

namespace ara323 {

// Passa-baixas ideal: mantém |f| <= fc, zera o resto.
Signal lowpass(const Signal& x, double fs, double fc);

// Passa-altas ideal: mantém |f| > fc, zera o resto.
Signal highpass(const Signal& x, double fs, double fc);

// Resposta em magnitude do filtro Butterworth de ordem n:
// |H(f)| = 1 / sqrt(1 + (f/fc)^(2n)).
double butterworthResponse(double f, double fc, int order);

// Média móvel no tempo (janela w, média parcial nas bordas).
Signal movingAverage(const Signal& x, size_t window);

}  // namespace ara323
