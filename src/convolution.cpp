// | Convolução linear, circular e o teorema da convolução.
#include "convolution.h"

#include <algorithm>
#include <cmath>

#include "fft.h"

namespace ara323 {

Signal convolveLinear(const Signal& a, const Signal& b) {
    if (a.empty() || b.empty()) return {};
    Signal out(a.size() + b.size() - 1, 0.0);
    for (size_t i = 0; i < a.size(); ++i) {
        for (size_t j = 0; j < b.size(); ++j) {
            out[i + j] += a[i] * b[j];
        }
    }
    return out;
}

Signal convolveCircular(const Signal& a, const Signal& b) {
    const size_t n = a.size();
    if (n == 0 || b.size() != n) return {};
    Signal out(n, 0.0);
    for (size_t k = 0; k < n; ++k) {
        double sum = 0.0;
        for (size_t j = 0; j < n; ++j) {
            size_t idx = (k + n - j) % n;
            sum += a[j] * b[idx];
        }
        out[k] = sum;
    }
    return out;
}

double convolutionTheoremError(const Signal& a, const Signal& b) {
    Signal direct = convolveLinear(a, b);
    const size_t n = nextPow2(direct.size());
    Spectrum A(n, Cplx(0.0, 0.0));
    Spectrum B(n, Cplx(0.0, 0.0));
    for (size_t i = 0; i < a.size(); ++i) A[i] = Cplx(a[i], 0.0);
    for (size_t i = 0; i < b.size(); ++i) B[i] = Cplx(b[i], 0.0);
    Spectrum FA = fftComplex(A);
    Spectrum FB = fftComplex(B);
    Spectrum prod(n);
    for (size_t i = 0; i < n; ++i) prod[i] = FA[i] * FB[i];
    Signal via = ifft(prod);
    double err = 0.0;
    for (size_t i = 0; i < direct.size(); ++i) {
        err = std::max(err, std::fabs(via[i] - direct[i]));
    }
    return err;
}

}  // namespace ara323
