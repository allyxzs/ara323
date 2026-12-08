// | Série de Fourier de ondas de período 2 pi.
#include "series.h"

#include <cmath>

namespace ara323 {

namespace {
const double kPi = std::acos(-1.0);

// Envolve t para o intervalo [-pi, pi).
double wrapPi(double t) {
    double w = std::fmod(t + kPi, 2.0 * kPi);
    if (w < 0.0) w += 2.0 * kPi;
    return w - kPi;
}

// Integral de Simpson de f em [a, b] com m intervalos (m par).
template <typename F>
double simpson(F f, double a, double b, int m) {
    if (m % 2 != 0) ++m;
    double h = (b - a) / static_cast<double>(m);
    double sum = f(a) + f(b);
    for (int i = 1; i < m; ++i) {
        double x = a + i * h;
        sum += (i % 2 == 0 ? 2.0 : 4.0) * f(x);
    }
    return sum * h / 3.0;
}

}  // namespace

std::string waveName(Wave w) {
    switch (w) {
        case Wave::Square: return "quadrada";
        case Wave::Sawtooth: return "serra";
        case Wave::Triangle: return "triangulo";
    }
    return "quadrada";
}

bool parseWave(const std::string& s, Wave& out) {
    if (s == "quadrada" || s == "square") {
        out = Wave::Square;
        return true;
    }
    if (s == "serra" || s == "sawtooth") {
        out = Wave::Sawtooth;
        return true;
    }
    if (s == "triangulo" || s == "triangle") {
        out = Wave::Triangle;
        return true;
    }
    return false;
}

double waveValue(Wave w, double t) {
    double x = wrapPi(t);
    switch (w) {
        case Wave::Square:
            return (x >= 0.0) ? 1.0 : -1.0;
        case Wave::Sawtooth:
            return x / kPi;
        case Wave::Triangle:
            return 1.0 - 2.0 * std::fabs(x) / kPi;
    }
    return 0.0;
}

double coefA(Wave w, int n) {
    if (n == 0) return 0.0;  // as três ondas têm média zero
    switch (w) {
        case Wave::Square:
        case Wave::Sawtooth:
            return 0.0;
        case Wave::Triangle:
            // a_n = 8 / (pi^2 n^2) para n ímpar, 0 para n par.
            if (n % 2 == 0) return 0.0;
            return 8.0 / (kPi * kPi * n * n);
    }
    return 0.0;
}

double coefB(Wave w, int n) {
    if (n <= 0) return 0.0;
    switch (w) {
        case Wave::Square:
            // b_k = 4 / (pi k) para k ímpar, 0 para k par.
            if (n % 2 == 0) return 0.0;
            return 4.0 / (kPi * n);
        case Wave::Sawtooth:
            // b_n = 2 (-1)^(n+1) / n.
            return 2.0 * ((n % 2 == 1) ? 1.0 : -1.0) / n;
        case Wave::Triangle:
            return 0.0;
    }
    return 0.0;
}

double coefANumeric(Wave w, int n, int intervals) {
    auto f = [w, n](double t) {
        return waveValue(w, t) * std::cos(n * t);
    };
    return simpson(f, -kPi, kPi, intervals) / kPi;
}

double coefBNumeric(Wave w, int n, int intervals) {
    auto f = [w, n](double t) {
        return waveValue(w, t) * std::sin(n * t);
    };
    return simpson(f, -kPi, kPi, intervals) / kPi;
}

double partialSum(Wave w, int harmonics, double t) {
    // "harmonics" é o número de termos da série: contam-se os
    // harmônicos com coeficiente não nulo, na ordem crescente de
    // n. Para a quadrada (só b_k ímpar), N=5 soma k=1,3,5,7,9;
    // para a serra (todos os b_n), N=5 soma n=1..5.
    double sum = coefA(w, 0) / 2.0;
    int counted = 0;
    for (int n = 1; counted < harmonics; ++n) {
        double an = coefA(w, n);
        double bn = coefB(w, n);
        if (an == 0.0 && bn == 0.0) continue;
        sum += an * std::cos(n * t) + bn * std::sin(n * t);
        ++counted;
    }
    return sum;
}

double maxPartialSum(Wave w, int harmonics, double tMax, double step) {
    double best = -1e300;
    for (double t = step; t <= tMax; t += step) {
        double v = partialSum(w, harmonics, t);
        if (v > best) best = v;
    }
    return best;
}

}  // namespace ara323
