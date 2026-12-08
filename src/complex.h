// | ARA 323 — tipos numéricos centrais.
//
// O projeto usa std::complex<double> da biblioteca padrão;
// não há tipo complexo próprio.
#pragma once

#include <complex>
#include <vector>

namespace ara323 {

using Cplx = std::complex<double>;

// Amostras de um sinal no tempo.
using Signal = std::vector<double>;

// Espectro (DFT/FFT): um número complexo por bin.
using Spectrum = std::vector<Cplx>;

}  // namespace ara323
