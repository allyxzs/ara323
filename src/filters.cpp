// | Filtros no domínio da frequência e no tempo.
#include "filters.h"

#include <algorithm>
#include <cmath>

#include "fft.h"

namespace ara323 {

namespace {

// Aplica uma máscara no espectro: keep(bin, f) diz se o bin
// de frequência f (Hz, com sinal) é mantido.
template <typename Keep>
Signal applyMask(const Signal& x, double fs, Keep keep) {
    const size_t n = x.size();
    if (n == 0) return {};
    Spectrum X = spectrumOf(x);
    for (size_t k = 0; k < n; ++k) {
        double f = (k <= n / 2)
                       ? static_cast<double>(k) * fs /
                             static_cast<double>(n)
                       : (static_cast<double>(k) -
                          static_cast<double>(n)) *
                             fs / static_cast<double>(n);
        if (!keep(f)) X[k] = Cplx(0.0, 0.0);
    }
    return inverseSpectrum(X);
}

}  // namespace

Signal lowpass(const Signal& x, double fs, double fc) {
    return applyMask(x, fs, [fc](double f) { return std::fabs(f) <= fc; });
}

Signal highpass(const Signal& x, double fs, double fc) {
    return applyMask(x, fs, [fc](double f) { return std::fabs(f) > fc; });
}

double butterworthResponse(double f, double fc, int order) {
    if (fc <= 0.0) return 0.0;
    double r = std::fabs(f) / fc;
    return 1.0 / std::sqrt(1.0 + std::pow(r, 2.0 * order));
}

Signal movingAverage(const Signal& x, size_t window) {
    if (x.empty() || window == 0) return x;
    Signal out(x.size());
    for (size_t i = 0; i < x.size(); ++i) {
        size_t start = (i + 1 >= window) ? i + 1 - window : 0;
        double sum = 0.0;
        for (size_t j = start; j <= i; ++j) sum += x[j];
        out[i] = sum / static_cast<double>(i - start + 1);
    }
    return out;
}

}  // namespace ara323
