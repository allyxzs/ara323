// | Transformada discreta de Fourier (DFT) e FFT (Cooley-Tukey).
//
// A FFT é implementada à mão, só com a biblioteca padrão.
// A DFT ingênua existe para conferir a FFT e para tamanhos
// que não são potência de 2.
#pragma once

#include <string>
#include <vector>

#include "complex.h"

namespace ara323 {

// Verdadeiro quando n é potência de 2 (n >= 1).
bool isPow2(size_t n);

// Menor potência de 2 maior ou igual a n (n >= 1).
size_t nextPow2(size_t n);

// DFT ingênua O(n²), vale para qualquer N.
Spectrum dft(const Signal& x);

// DFT inversa ingênua.
Signal idft(const Spectrum& X);

// FFT radix-2 iterativa (Cooley-Tukey) sobre amostras reais.
// Exige N potência de 2; lança std::invalid_argument caso contrário.
Spectrum fft(const Signal& x);

// FFT radix-2 iterativa sobre espectro complexo.
Spectrum fftComplex(const Spectrum& x);

// FFT inversa (espectro -> amostras reais).
Signal ifft(const Spectrum& X);

// FFT inversa complexa (espectro -> espectro).
Spectrum ifftComplex(const Spectrum& X);

// Espectro por FFT quando N é potência de 2, por DFT caso contrário.
Spectrum spectrumOf(const Signal& x);

// Inverso de spectrumOf.
Signal inverseSpectrum(const Spectrum& X);

// Magnitudes |X[k]| de cada bin.
std::vector<double> magnitude(const Spectrum& X);

// Fases arg(X[k]) de cada bin, em radianos.
std::vector<double> phase(const Spectrum& X);

// Frequências dos bins 0..N/2 (Hz) para N amostras à taxa fs.
std::vector<double> freqBins(size_t n, double fs);

// Frequência dominante (Hz): bin 0..N/2 de maior magnitude,
// calculado por DFT direta (vale para qualquer N).
double dominantFrequency(const Signal& x, double fs);

// Amplitude da componente de frequência f (Hz) por projeção
// DFT direta: 2/N * |sum x[n] * e^(-2 pi i f n / fs)|.
double amplitudeAt(const Signal& x, double freq, double fs);

}  // namespace ara323
