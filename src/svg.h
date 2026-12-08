// | Gráficos SVG puros: onda no tempo, espectro em frequência
// e somas parciais da série de Fourier.
//
// As funções só recebem os dados e devolvem o texto do SVG.
#pragma once

#include <string>
#include <vector>

#include "complex.h"
#include "series.h"

namespace ara323 {

// Série temporal: amostras x[n] à taxa fs, eixo do tempo em s.
std::string plotWaveform(const Signal& x, double fs);

// Espectro: hastes de magnitude por frequência (0..fs/2).
std::string plotSpectrum(const std::vector<double>& freqs,
                         const std::vector<double>& mags);

// Somas parciais da série de Fourier sobrepostas, para a lista
// de contagens de harmônicos (ex.: {1, 3, 5, 9}), em [-pi, pi].
std::string plotSeries(Wave w, const std::vector<int>& harmonics);

}  // namespace ara323
