// | Geradores de sinais determinísticos.
#include "signals.h"

#include <cmath>
#include <random>

namespace ara323 {

namespace {
const double kPi = std::acos(-1.0);

double tOf(size_t n, double fs) { return static_cast<double>(n) / fs; }

}  // namespace

std::string signalKindName(SignalKind k) {
    switch (k) {
        case SignalKind::Sine: return "seno";
        case SignalKind::Square: return "quadrada";
        case SignalKind::Sawtooth: return "serra";
        case SignalKind::Triangle: return "triangulo";
        case SignalKind::Chirp: return "chirp";
        case SignalKind::Noise: return "ruido";
    }
    return "seno";
}

bool parseSignalKind(const std::string& s, SignalKind& out) {
    if (s == "seno" || s == "sine") { out = SignalKind::Sine; return true; }
    if (s == "quadrada" || s == "square") {
        out = SignalKind::Square;
        return true;
    }
    if (s == "serra" || s == "sawtooth") {
        out = SignalKind::Sawtooth;
        return true;
    }
    if (s == "triangulo" || s == "triangle") {
        out = SignalKind::Triangle;
        return true;
    }
    if (s == "chirp") { out = SignalKind::Chirp; return true; }
    if (s == "ruido" || s == "noise") {
        out = SignalKind::Noise;
        return true;
    }
    return false;
}

std::vector<std::pair<std::string, std::string>> allSignals() {
    return {
        {"seno", "Seno puro: sin(2 pi f t)"},
        {"quadrada", "Onda quadrada: +1 / -1"},
        {"serra", "Dente de serra: rampa de -1 a +1"},
        {"triangulo", "Onda triangular: pico 1, vale -1"},
        {"chirp", "Chirp linear: a frequência sobe de f até 2f"},
        {"ruido", "Ruído branco uniforme, semente fixa 42"},
    };
}

Signal sine(double freq, size_t n, double fs) {
    Signal x(n);
    for (size_t i = 0; i < n; ++i) {
        x[i] = std::sin(2.0 * kPi * freq * tOf(i, fs));
    }
    return x;
}

Signal square(double freq, size_t n, double fs) {
    Signal x(n);
    for (size_t i = 0; i < n; ++i) {
        double s = std::sin(2.0 * kPi * freq * tOf(i, fs));
        x[i] = (s >= 0.0) ? 1.0 : -1.0;
    }
    return x;
}

Signal sawtooth(double freq, size_t n, double fs) {
    Signal x(n);
    for (size_t i = 0; i < n; ++i) {
        double ph = freq * tOf(i, fs);
        double frac = ph - std::floor(ph);
        x[i] = 2.0 * frac - 1.0;
    }
    return x;
}

Signal triangle(double freq, size_t n, double fs) {
    Signal x(n);
    for (size_t i = 0; i < n; ++i) {
        double s = std::sin(2.0 * kPi * freq * tOf(i, fs));
        x[i] = (2.0 / kPi) * std::asin(s);
    }
    return x;
}

Signal chirp(double f0, double f1, size_t n, double fs) {
    Signal x(n);
    double T = static_cast<double>(n) / fs;
    for (size_t i = 0; i < n; ++i) {
        double t = tOf(i, fs);
        double phase = 2.0 * kPi * (f0 * t + (f1 - f0) * t * t / (2.0 * T));
        x[i] = std::sin(phase);
    }
    return x;
}

Signal noise(size_t n, unsigned seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> dist(-1.0, 1.0);
    Signal x(n);
    for (size_t i = 0; i < n; ++i) x[i] = dist(rng);
    return x;
}

Signal twoTone(double f1, double f2, size_t n, double fs) {
    Signal x(n);
    for (size_t i = 0; i < n; ++i) {
        double t = tOf(i, fs);
        x[i] = std::sin(2.0 * kPi * f1 * t) + std::sin(2.0 * kPi * f2 * t);
    }
    return x;
}

Signal makeSignal(SignalKind kind, double freq, size_t n, double fs) {
    switch (kind) {
        case SignalKind::Sine: return sine(freq, n, fs);
        case SignalKind::Square: return square(freq, n, fs);
        case SignalKind::Sawtooth: return sawtooth(freq, n, fs);
        case SignalKind::Triangle: return triangle(freq, n, fs);
        case SignalKind::Chirp: return chirp(freq, 2.0 * freq, n, fs);
        case SignalKind::Noise: return noise(n);
    }
    return sine(freq, n, fs);
}

}  // namespace ara323
