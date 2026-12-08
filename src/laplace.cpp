// | Transformada de Laplace: tabela + integração numérica.
#include "laplace.h"

#include <cmath>
#include <stdexcept>

namespace ara323 {

namespace {
const double kPi = std::acos(-1.0);

// n! por tgamma (n inteiro >= 0).
double factorial(int n) { return std::tgamma(n + 1.0); }

}  // namespace

std::string laplaceFuncName(LaplaceFunc f) {
    switch (f) {
        case LaplaceFunc::Exp: return "exp";
        case LaplaceFunc::Sin: return "seno";
        case LaplaceFunc::Cos: return "cos";
        case LaplaceFunc::Step: return "degrau";
        case LaplaceFunc::Power: return "t";
    }
    return "exp";
}

bool parseLaplaceFunc(const std::string& s, LaplaceFunc& out) {
    if (s == "exp") { out = LaplaceFunc::Exp; return true; }
    if (s == "seno" || s == "sin") { out = LaplaceFunc::Sin; return true; }
    if (s == "cos") { out = LaplaceFunc::Cos; return true; }
    if (s == "degrau" || s == "step") {
        out = LaplaceFunc::Step;
        return true;
    }
    if (s == "t" || s == "potencia" || s == "power") {
        out = LaplaceFunc::Power;
        return true;
    }
    return false;
}

double laplaceFuncValue(LaplaceFunc f, double a, double t) {
    switch (f) {
        case LaplaceFunc::Exp: return std::exp(-a * t);
        case LaplaceFunc::Sin: return std::sin(a * t);
        case LaplaceFunc::Cos: return std::cos(a * t);
        case LaplaceFunc::Step: return 1.0;
        case LaplaceFunc::Power: return std::pow(t, a);
    }
    return 0.0;
}

std::optional<double> laplaceTable(LaplaceFunc f, double a, double s) {
    switch (f) {
        case LaplaceFunc::Exp:
            // L{e^(-a t)} = 1 / (s + a).
            if (s + a <= 0.0) return std::nullopt;
            return 1.0 / (s + a);
        case LaplaceFunc::Sin:
            // L{sin(a t)} = a / (s^2 + a^2).
            if (s * s + a * a <= 0.0) return std::nullopt;
            return a / (s * s + a * a);
        case LaplaceFunc::Cos:
            // L{cos(a t)} = s / (s^2 + a^2).
            if (s * s + a * a <= 0.0) return std::nullopt;
            return s / (s * s + a * a);
        case LaplaceFunc::Step:
            // L{1} = 1 / s.
            if (s <= 0.0) return std::nullopt;
            return 1.0 / s;
        case LaplaceFunc::Power: {
            // L{t^n} = n! / s^(n+1), n inteiro >= 0.
            if (s <= 0.0) return std::nullopt;
            double n = std::round(a);
            if (n < 0.0 || std::fabs(a - n) > 1e-9) return std::nullopt;
            return factorial(static_cast<int>(n)) /
                   std::pow(s, n + 1.0);
        }
    }
    return std::nullopt;
}

double laplaceNumeric(LaplaceFunc f, double a, double s, double T,
                      int steps) {
    if (steps % 2 != 0) ++steps;
    double h = T / static_cast<double>(steps);
    auto g = [f, a, s](double t) {
        return std::exp(-s * t) * laplaceFuncValue(f, a, t);
    };
    double sum = g(0.0) + g(T);
    for (int i = 1; i < steps; ++i) {
        double t = i * h;
        sum += (i % 2 == 0 ? 2.0 : 4.0) * g(t);
    }
    return sum * h / 3.0;
}

double laplaceNumericAuto(LaplaceFunc f, double a, double s) {
    if (s > 1e-9) {
        // T cobre a cauda: e^(-s T) <= e^-30.
        double T = std::max(20.0, 30.0 / s);
        if (T > 200.0) T = 200.0;
        int steps = static_cast<int>(std::ceil(T / 0.001));
        return laplaceNumeric(f, a, s, T, steps);
    }
    // s = 0: só funções senoidais convergem (no sentido do
    // limite com o termo de borda anulado).
    if ((f == LaplaceFunc::Sin || f == LaplaceFunc::Cos) && a > 0.0) {
        double period = 2.0 * kPi / a;
        // T >= 50, múltiplo do período; para o seno, com um
        // quarto de período a mais (cos(aT) = 0); para o
        // cosseno, período inteiro (sin(aT) = 0).
        double k = std::ceil(50.0 / period);
        double T = (f == LaplaceFunc::Sin)
                       ? period * (k + 0.25)
                       : period * k;
        int steps = static_cast<int>(std::ceil(T / 0.001));
        return laplaceNumeric(f, a, s, T, steps);
    }
    throw std::invalid_argument(
        "Laplace numérica: integral diverge para s = 0 nesta função");
}

}  // namespace ara323
