// | Testes do ARA 323 — runner próprio, sem framework.
//
// Cada teste é um par (nome, passou?). O runner imprime
// [OK]/[FALHOU] por teste e, no fim, o total; sai com erro
// se algum teste falhar.
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "convolution.h"
#include "fft.h"
#include "filters.h"
#include "json.h"
#include "laplace.h"
#include "series.h"
#include "signals.h"
#include "svg.h"
#include "web.h"

namespace {

using namespace ara323;

const double kPi = std::acos(-1.0);
int g_passed = 0;
int g_failed = 0;

void check(const std::string& name, bool ok) {
    std::cout << (ok ? "[OK] " : "[FALHOU] ") << name << "\n";
    if (ok) {
        ++g_passed;
    } else {
        ++g_failed;
    }
}

bool approx(double tol, double a, double b) {
    return std::fabs(a - b) < tol;
}

bool contains(const std::string& hay, const std::string& needle) {
    return hay.find(needle) != std::string::npos;
}

// Sinal fixo usado nos testes de FFT/DFT/Parseval.
Signal fixedSignal() { return {1, 2, -1, 0.5, 3, -2, 0, 1}; }

// Dois tons: 1 Hz + 20 Hz, fs = 100 Hz, N = 200.
Signal twoToneSignal() { return twoTone(1.0, 20.0, 200, 100.0); }

}  // namespace

int main() {
    // ------------------------------------------------ FFT (10 testes)
    {
        Spectrum X = fft({1, 0, 0, 0});
        bool ok = X.size() == 4;
        for (size_t k = 0; k < 4 && ok; ++k) {
            ok = approx(1e-12, X[k].real(), 1.0) &&
                 approx(1e-12, X[k].imag(), 0.0);
        }
        check("fft [1,0,0,0] -> [1,1,1,1]", ok);
    }
    {
        Spectrum X = fft({0, 1, 0, 0});
        // X[k] = e^(-i pi k / 2): 1, -i, -1, i.
        bool ok = approx(1e-12, X[0].real(), 1.0) &&
                  approx(1e-12, X[0].imag(), 0.0) &&
                  approx(1e-12, X[1].real(), 0.0) &&
                  approx(1e-12, X[1].imag(), -1.0) &&
                  approx(1e-12, X[2].real(), -1.0) &&
                  approx(1e-12, X[2].imag(), 0.0) &&
                  approx(1e-12, X[3].real(), 0.0) &&
                  approx(1e-12, X[3].imag(), 1.0);
        check("fft [0,1,0,0] -> [1,-i,-1,i]", ok);
    }
    {
        Signal s;
        for (int n = 0; n < 8; ++n) s.push_back(std::sin(2.0 * kPi * n / 8.0));
        std::vector<double> m = magnitude(fft(s));
        check("fft seno N=8: |X[1]| = 4", approx(1e-9, m[1], 4.0));
        check("fft seno N=8: |X[7]| = 4", approx(1e-9, m[7], 4.0));
        bool rest = true;
        for (size_t k = 0; k < m.size(); ++k) {
            if (k != 1 && k != 7) rest = rest && m[k] < 1e-9;
        }
        check("fft seno N=8: demais bins < 1e-9", rest);
    }
    {
        Signal x = fixedSignal();
        Spectrum X = fft(x);
        double lhs = 0.0, rhs = 0.0;
        for (double v : x) lhs += v * v;
        for (const auto& c : X) rhs += std::norm(c);
        rhs /= static_cast<double>(x.size());
        check("Parseval: sum |x|^2 == (1/N) sum |X|^2",
              approx(1e-9, lhs, rhs));
    }
    {
        Signal x = fixedSignal();
        Spectrum a = fft(x);
        Spectrum b = dft(x);
        double err = 0.0;
        for (size_t i = 0; i < a.size(); ++i) {
            err = std::max(err, std::abs(a[i] - b[i]));
        }
        check("FFT vs DFT: erro < 1e-9", err < 1e-9);
    }
    {
        Signal x = fixedSignal();
        Signal back = ifft(fft(x));
        double err = 0.0;
        for (size_t i = 0; i < x.size(); ++i) {
            err = std::max(err, std::fabs(back[i] - x[i]));
        }
        check("IFFT(FFT(x)) == x (erro < 1e-9)", err < 1e-9);
    }
    {
        bool threw = false;
        try {
            fft({1, 2, 3});
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        check("fft rejeita N=3 (nao potencia de 2)", threw);
    }
    {
        Spectrum X = fft({7.0});
        check("fft N=1 e identidade",
              X.size() == 1 && approx(1e-12, X[0].real(), 7.0));
    }

    // ------------------------------------------- série de Fourier
    check("serie quadrada: b_1 = 4/pi",
          approx(1e-12, coefB(Wave::Square, 1), 4.0 / kPi));
    check("serie quadrada: b_3 = 4/(3 pi)",
          approx(1e-12, coefB(Wave::Square, 3), 4.0 / (3.0 * kPi)));
    check("serie quadrada: b_2 = 0",
          approx(1e-12, coefB(Wave::Square, 2), 0.0));
    check("serie quadrada: a_1 = 0",
          approx(1e-12, coefA(Wave::Square, 1), 0.0));
    check("soma parcial N=1 em t=pi/2 = 4/pi",
          approx(1e-6, partialSum(Wave::Square, 1, kPi / 2.0),
                 4.0 / kPi));
    {
        // Soma pela fórmula, não um número inventado:
        // (4/pi)(1 - 1/3 + 1/5 - 1/7 + 1/9).
        double esperado = (4.0 / kPi) *
                          (1.0 - 1.0 / 3.0 + 1.0 / 5.0 - 1.0 / 7.0 +
                           1.0 / 9.0);
        check("soma parcial N=5 em t=pi/2 (pela formula)",
              approx(1e-9, partialSum(Wave::Square, 5, kPi / 2.0),
                     esperado));
    }
    {
        // O pico do overshoot de Gibbs com N=50 termos (k até 99)
        // fica em t ~= pi/100 (primeiro máximo depois de t=0),
        // com valor 1.1790. Em t=0.05 o valor é 0.9867 — abaixo
        // de 1 — por isso o teste usa o pico, não um t arbitrário.
        check("Gibbs: soma N=50 em t=pi/100 > 1.15",
              partialSum(Wave::Square, 50, kPi / 100.0) > 1.15);
    }
    check("serie serra: b_1 = 2",
          approx(1e-12, coefB(Wave::Sawtooth, 1), 2.0));
    check("serie triangulo: a_1 = 8/pi^2",
          approx(1e-12, coefA(Wave::Triangle, 1),
                 8.0 / (kPi * kPi)));
    check("serie quadrada numerica: b_1 ~= 4/pi",
          approx(1e-6, coefBNumeric(Wave::Square, 1), 4.0 / kPi));
    check("serie triangulo numerica: a_1 ~= 8/pi^2",
          approx(1e-6, coefANumeric(Wave::Triangle, 1),
                 8.0 / (kPi * kPi)));

    // -------------------------------------------------- convolução
    {
        Signal c = convolveLinear({1, 2, 3}, {0, 1, 0.5});
        Signal esperado = {0, 1, 2.5, 4, 1.5};
        bool ok = c.size() == esperado.size();
        for (size_t i = 0; i < c.size() && ok; ++i) {
            ok = approx(1e-12, c[i], esperado[i]);
        }
        check("convolucao [1,2,3]*[0,1,0.5] = [0,1,2.5,4,1.5]", ok);
        check("convolucao: comprimento 5", c.size() == 5);
    }
    check("teorema da convolucao: erro < 1e-9",
          convolutionTheoremError({1, 2, 3}, {0, 1, 0.5}) < 1e-9);
    {
        Signal c = convolveCircular({1, 2}, {3, 4});
        check("convolucao circular [1,2] o [3,4] = [11,10]",
              c.size() == 2 && approx(1e-12, c[0], 11.0) &&
                  approx(1e-12, c[1], 10.0));
    }

    // ------------------------------------------------------ Laplace
    auto tab = [](LaplaceFunc f, double a, double s) {
        auto v = laplaceTable(f, a, s);
        return v.has_value() ? v.value() : -1e300;
    };
    check("Laplace tabela: L{e^(-2t)} s=1 = 1/3",
          approx(1e-12, tab(LaplaceFunc::Exp, 2, 1), 1.0 / 3.0));
    check("Laplace tabela: L{sin(3t)} s=0 = 1/3",
          approx(1e-12, tab(LaplaceFunc::Sin, 3, 0), 1.0 / 3.0));
    check("Laplace tabela: L{1} s=2 = 0.5",
          approx(1e-12, tab(LaplaceFunc::Step, 0, 2), 0.5));
    check("Laplace tabela: L{t} s=2 = 0.25",
          approx(1e-12, tab(LaplaceFunc::Power, 1, 2), 0.25));
    check("Laplace numerica: exp(-2t) s=1 ~= 1/3",
          approx(1e-4, laplaceNumericAuto(LaplaceFunc::Exp, 2, 1),
                 1.0 / 3.0));
    check("Laplace numerica: sin(3t) s=0 ~= 1/3",
          approx(1e-4, laplaceNumericAuto(LaplaceFunc::Sin, 3, 0),
                 1.0 / 3.0));
    check("Laplace numerica: degrau s=2 ~= 0.5",
          approx(1e-4, laplaceNumericAuto(LaplaceFunc::Step, 0, 2),
                 0.5));
    check("Laplace numerica: t s=2 ~= 0.25",
          approx(1e-4, laplaceNumericAuto(LaplaceFunc::Power, 1, 2),
                 0.25));

    // ------------------------------------------------------- filtros
    {
        Signal dois = twoToneSignal();
        Signal pb = lowpass(dois, 100.0, 5.0);
        double a1 = amplitudeAt(pb, 1.0, 100.0);
        double a20 = amplitudeAt(pb, 20.0, 100.0);
        check("passa-baixas: 1 Hz preservado (0.8..1.2)",
              a1 > 0.8 && a1 < 1.2);
        check("passa-baixas: 20 Hz atenuado (< 5%)", a20 < 0.05);
    }
    {
        Signal dois = twoToneSignal();
        Signal pa = highpass(dois, 100.0, 5.0);
        double a1 = amplitudeAt(pa, 1.0, 100.0);
        double a20 = amplitudeAt(pa, 20.0, 100.0);
        check("passa-altas: 20 Hz preservado (0.8..1.2)",
              a20 > 0.8 && a20 < 1.2);
        check("passa-altas: 1 Hz atenuado (< 5%)", a1 < 0.05);
    }
    check("Butterworth: |H(fc)| = 1/sqrt(2)",
          approx(1e-3, butterworthResponse(5.0, 5.0, 2),
                 1.0 / std::sqrt(2.0)));
    check("Butterworth: |H(20 Hz)| ~= 0.0624",
          approx(1e-3, butterworthResponse(20.0, 5.0, 2), 0.0624));
    {
        Signal c = {3, 3, 3, 3, 3};
        Signal m = movingAverage(c, 3);
        bool ok = m.size() == 5;
        for (double v : m) ok = ok && approx(1e-12, v, 3.0);
        check("media movel de sinal constante", ok);
    }

    // ------------------------------------------- frequência dominante
    {
        Signal s = sine(5.0, 100, 100.0);
        check("frequencia dominante: seno 5 Hz -> 5 Hz",
              approx(1e-9, dominantFrequency(s, 100.0), 5.0));
    }

    // -------------------------------------------------------- sinais
    {
        Signal s = sine(1.0, 4, 4.0);
        check("seno(1 Hz, N=4, fs=4) = [0,1,0,-1]",
              approx(1e-12, s[0], 0.0) && approx(1e-12, s[1], 1.0) &&
                  approx(1e-12, s[2], 0.0) &&
                  approx(1e-12, s[3], -1.0));
    }
    {
        Signal s = square(1.0, 4, 4.0);
        check("quadrada(1 Hz, N=4, fs=4) = [1,1,1,-1]",
              approx(1e-12, s[0], 1.0) && approx(1e-12, s[1], 1.0) &&
                  approx(1e-12, s[2], 1.0) &&
                  approx(1e-12, s[3], -1.0));
    }
    {
        Signal a = noise(10);
        Signal b = noise(10);
        check("ruido reproduzivel (mesma semente)", a == b);
    }

    // ----------------------------------------------------------- JSON
    check("jsonEscape escapa aspas",
          jsonEscape("a\"b") == "\"a\\\"b\"");
    check("jsonDoubles formata [1, 2.5]",
          jsonDoubles({1.0, 2.5}) == "[1,2.5]");

    // ------------------------------------------------------------ SVG
    {
        std::string s = plotWaveform(sine(1.0, 100, 100.0), 100.0);
        check("plotWaveform contem svg e polyline",
              contains(s, "<svg") && contains(s, "polyline"));
    }
    {
        Signal s = sine(5.0, 100, 100.0);
        std::vector<double> m = magnitude(spectrumOf(s));
        std::vector<double> f = freqBins(s.size(), 100.0);
        std::string svg = plotSpectrum(f, m);
        check("plotSpectrum contem svg e polyline",
              contains(svg, "<svg") && contains(svg, "polyline"));
    }
    {
        std::string s = plotSeries(Wave::Square, {1, 3, 5, 9});
        check("plotSeries contem svg e polyline",
              contains(s, "<svg") && contains(s, "polyline"));
    }

    // ------------------------------------------------------------ Web
    {
        auto r = handleRequest("GET", "/");
        check("GET / -> 200 com ARA 323",
              r.status == 200 && contains(r.body, "ARA 323"));
    }
    {
        auto r = handleRequest("GET", "/api/espectro");
        check("GET /api/espectro sem sinal -> 400", r.status == 400);
    }
    {
        auto r = handleRequest(
            "GET", "/api/espectro?sinal=seno&freq=5&n=100&taxa=100");
        check("GET /api/espectro seno -> 200 com dominante",
              r.status == 200 && contains(r.body, "dominante"));
    }
    {
        auto r = handleRequest("GET", "/api/nada");
        check("GET rota desconhecida -> 404", r.status == 404);
    }
    {
        auto r = handleRequest("POST", "/");
        check("POST / -> 405", r.status == 405);
    }

    std::cout << "\n" << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed > 0 ? 1 : 0;
}
