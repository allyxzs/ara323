// | DFT e FFT (Cooley-Tukey radix-2 iterativa).
#include "fft.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace ara323 {

namespace {
const double kPi = std::acos(-1.0);

// Exponencial complexa e^(-2 pi i k n / N).
Cplx twiddle(size_t k, size_t n, size_t N) {
    double ang = -2.0 * kPi * static_cast<double>(k * n) /
                 static_cast<double>(N);
    return Cplx(std::cos(ang), std::sin(ang));
}

}  // namespace

bool isPow2(size_t n) { return n >= 1 && (n & (n - 1)) == 0; }

size_t nextPow2(size_t n) {
    if (n <= 1) return 1;
    size_t p = 1;
    while (p < n) p <<= 1;
    return p;
}

Spectrum dft(const Signal& x) {
    const size_t n = x.size();
    Spectrum X(n);
    for (size_t k = 0; k < n; ++k) {
        Cplx sum(0.0, 0.0);
        for (size_t m = 0; m < n; ++m) {
            sum += x[m] * twiddle(k, m, n);
        }
        X[k] = sum;
    }
    return X;
}

Signal idft(const Spectrum& X) {
    const size_t n = X.size();
    Signal x(n, 0.0);
    for (size_t m = 0; m < n; ++m) {
        Cplx sum(0.0, 0.0);
        for (size_t k = 0; k < n; ++k) {
            double ang = 2.0 * kPi * static_cast<double>(k * m) /
                         static_cast<double>(n);
            sum += X[k] * Cplx(std::cos(ang), std::sin(ang));
        }
        x[m] = sum.real() / static_cast<double>(n);
    }
    return x;
}

Spectrum fftComplex(const Spectrum& input) {
    const size_t n = input.size();
    if (n == 0) {
        throw std::invalid_argument("FFT: sinal vazio");
    }
    if (!isPow2(n)) {
        throw std::invalid_argument(
            "FFT: N deve ser potência de 2 (recebido " +
            std::to_string(n) + ")");
    }
    Spectrum a = input;
    // Reordenação bit-reversa.
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    // Borboletas, do menor para o maior bloco.
    for (size_t len = 2; len <= n; len <<= 1) {
        double ang = -2.0 * kPi / static_cast<double>(len);
        Cplx wlen(std::cos(ang), std::sin(ang));
        for (size_t i = 0; i < n; i += len) {
            Cplx w(1.0, 0.0);
            for (size_t k = 0; k < len / 2; ++k) {
                Cplx u = a[i + k];
                Cplx v = a[i + k + len / 2] * w;
                a[i + k] = u + v;
                a[i + k + len / 2] = u - v;
                w *= wlen;
            }
        }
    }
    return a;
}

Spectrum fft(const Signal& x) {
    Spectrum input(x.size());
    for (size_t i = 0; i < x.size(); ++i) input[i] = Cplx(x[i], 0.0);
    return fftComplex(input);
}

Spectrum ifftComplex(const Spectrum& X) {
    const size_t n = X.size();
    Spectrum conjIn(n);
    for (size_t i = 0; i < n; ++i) conjIn[i] = std::conj(X[i]);
    Spectrum out = fftComplex(conjIn);
    const double inv = 1.0 / static_cast<double>(n);
    for (size_t i = 0; i < n; ++i) out[i] = std::conj(out[i]) * inv;
    return out;
}

Signal ifft(const Spectrum& X) {
    Spectrum out = ifftComplex(X);
    Signal x(out.size());
    for (size_t i = 0; i < out.size(); ++i) x[i] = out[i].real();
    return x;
}

Spectrum spectrumOf(const Signal& x) {
    if (isPow2(x.size())) return fft(x);
    return dft(x);
}

Signal inverseSpectrum(const Spectrum& X) {
    if (isPow2(X.size())) return ifft(X);
    return idft(X);
}

std::vector<double> magnitude(const Spectrum& X) {
    std::vector<double> m(X.size());
    for (size_t i = 0; i < X.size(); ++i) m[i] = std::abs(X[i]);
    return m;
}

std::vector<double> phase(const Spectrum& X) {
    std::vector<double> p(X.size());
    for (size_t i = 0; i < X.size(); ++i) p[i] = std::arg(X[i]);
    return p;
}

std::vector<double> freqBins(size_t n, double fs) {
    std::vector<double> f(n / 2 + 1);
    for (size_t k = 0; k <= n / 2; ++k) {
        f[k] = static_cast<double>(k) * fs / static_cast<double>(n);
    }
    return f;
}

double dominantFrequency(const Signal& x, double fs) {
    const size_t n = x.size();
    if (n == 0) return 0.0;
    size_t best = 0;
    double bestMag = -1.0;
    for (size_t k = 0; k <= n / 2; ++k) {
        Cplx sum(0.0, 0.0);
        for (size_t m = 0; m < n; ++m) {
            sum += x[m] * twiddle(k, m, n);
        }
        double mag = std::abs(sum);
        if (mag > bestMag) {
            bestMag = mag;
            best = k;
        }
    }
    return static_cast<double>(best) * fs / static_cast<double>(n);
}

double amplitudeAt(const Signal& x, double freq, double fs) {
    const size_t n = x.size();
    if (n == 0) return 0.0;
    Cplx sum(0.0, 0.0);
    for (size_t m = 0; m < n; ++m) {
        double ang = -2.0 * kPi * freq * static_cast<double>(m) / fs;
        sum += x[m] * Cplx(std::cos(ang), std::sin(ang));
    }
    double factor = (freq == 0.0) ? 1.0 : 2.0;
    return factor * std::abs(sum) / static_cast<double>(n);
}

}  // namespace ara323
