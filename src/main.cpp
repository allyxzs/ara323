// | ARA 323 — agente de transformadas de Fourier em C++.
//
// CLI sem dependências externas:
// * ara323 --version — imprime a versão
// * ara323 ou ara323 demo — relatório completo
// * ara323 espectro --sinal <nome> --freq <f> --n <N> --taxa <fs>
// * ara323 serie --onda <nome> --harmonicos <N> --t <tempo>
// * ara323 laplace --funcao <nome> --param <a> --s <s>
// * ara323 convolucao --a 1,2,3 --b 0,1,0.5
// * ara323 filtro --corte <fc> --tipo <baixo|alto>
// * ara323 serve [--port 3230] — servidor web local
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
#include "web.h"

namespace {

using namespace ara323;

const std::string kVersion = "1.0.0";
const double kPi = std::acos(-1.0);

// Formata um double em decimal simples: 14 em vez de 14.0
// quando inteiro, e 0.01 em vez de 1.0e-2 (o 'show' do Haskell
// não existe aqui, mas o ostream faz o mesmo). Até 6 casas.
std::string fmt(double x) {
    if (x == std::round(x) && std::fabs(x) < 1e15) {
        return std::to_string(static_cast<long long>(std::llround(x)));
    }
    if (std::fabs(x) >= 1e-6 && std::fabs(x) < 1e15) {
        double sign = (x < 0.0) ? -1.0 : 1.0;
        long long scaled =
            static_cast<long long>(std::llround(std::fabs(x) * 1e6));
        long long ip = scaled / 1000000;
        long long fp = scaled % 1000000;
        std::string frac = std::to_string(fp);
        frac = std::string(6 - frac.size(), '0') + frac;
        while (!frac.empty() && frac.back() == '0') frac.pop_back();
        std::string out = std::to_string(ip);
        if (!frac.empty()) out += "." + frac;
        return (sign < 0.0 ? "-" : "") + out;
    }
    return fmtNum(x);
}

// Formata em notação científica curta para erros pequenos.
std::string fmtErr(double x) {
    if (x == 0.0) return "0";
    if (x < 1e-4) return fmtNum(x);
    return fmt(x);
}

std::string usage() {
    return "ARA 323 " + kVersion +
           " — agente de transformadas de Fourier\n"
           "\n"
           "Uso:\n"
           "  ara323                  relatório demo (padrão)\n"
           "  ara323 demo             relatório completo\n"
           "  ara323 espectro --sinal <nome> --freq <f> --n <N> "
           "--taxa <fs>\n"
           "  ara323 serie --onda <nome> --harmonicos <N> --t <tempo>\n"
           "  ara323 laplace --funcao <nome> --param <a> --s <s>\n"
           "  ara323 convolucao --a 1,2,3 --b 0,1,0.5\n"
           "  ara323 filtro --corte <fc> --tipo <baixo|alto>\n"
           "  ara323 serve [--port 3230]    servidor web em 127.0.0.1\n"
           "  ara323 --version        imprime a versão\n"
           "  ara323 --help           esta ajuda\n"
           "\n"
           "Sinais: seno quadrada serra triangulo chirp ruido\n"
           "Ondas: quadrada serra triangulo\n"
           "Laplace: exp seno cos degrau t\n";
}

bool readDouble(const std::string& s, double& out) {
    try {
        size_t used = 0;
        out = std::stod(s, &used);
        return used == s.size();
    } catch (...) {
        return false;
    }
}

bool readInt(const std::string& s, int& out) {
    try {
        size_t used = 0;
        out = std::stoi(s, &used);
        return used == s.size();
    } catch (...) {
        return false;
    }
}

// Extrai pares --chave valor da lista de argumentos.
std::vector<std::pair<std::string, std::string>> parseFlags(
    const std::vector<std::string>& args) {
    std::vector<std::pair<std::string, std::string>> out;
    for (size_t i = 0; i + 1 < args.size(); i += 2) {
        if (args[i].rfind("--", 0) == 0) {
            out.push_back({args[i].substr(2), args[i + 1]});
        }
    }
    return out;
}

const std::string* flag(
    const std::vector<std::pair<std::string, std::string>>& flags,
    const std::string& key) {
    for (const auto& kv : flags) {
        if (kv.first == key) return &kv.second;
    }
    return nullptr;
}

int fail(const std::string& msg) {
    std::cout << "erro: " << msg << "\n";
    return 2;
}

// ------------------------------------------------------------ demo
int cmdDemo() {
    std::cout << "ARA 323 — Transformadas de Fourier (demo)\n";
    std::cout << "FFT radix-2, série de Fourier, Laplace, convolução, "
                 "filtros\n\n";

    // FFT do seno: x[n] = sin(2 pi n / 8), N = 8.
    Signal sen;
    for (int n = 0; n < 8; ++n) sen.push_back(std::sin(2.0 * kPi * n / 8.0));
    Spectrum X = fft(sen);
    std::vector<double> mags = magnitude(X);
    std::cout << "Seno sin(2 pi n / 8), N = 8 — magnitudes |X[k]|: \n  ";
    for (size_t k = 0; k < mags.size(); ++k) {
        std::cout << "X[" << k << "]=" << fmt(mags[k]) << "  ";
    }
    std::cout << "\n  bin dominante: "
              << fmt(dominantFrequency(sen, 8.0)) << " Hz (fs = 8 Hz)\n\n";

    // FFT vs DFT e Parseval.
    Signal fixed = {1, 2, -1, 0.5, 3, -2, 0, 1};
    Spectrum f1v = fft(fixed);
    Spectrum f2v = dft(fixed);
    double errFft = 0.0, e1 = 0.0, e2 = 0.0;
    for (size_t i = 0; i < f1v.size(); ++i) {
        errFft = std::max(errFft, std::abs(f1v[i] - f2v[i]));
    }
    for (double v : fixed) e1 += v * v;
    for (const auto& c : f1v) e2 += std::norm(c);
    e2 /= static_cast<double>(fixed.size());
    std::cout << "FFT vs DFT (sinal fixo N=8): erro máximo " << fmtErr(errFft)
              << "\n";
    std::cout << "Parseval: sum |x|^2 = " << fmt(e1)
              << ", (1/N) sum |X|^2 = " << fmt(e2) << "\n\n";

    // Série de Fourier da quadrada em t = pi/2.
    double t = kPi / 2.0;
    std::cout << "Onda quadrada em t = pi/2 (valor exato: 1):\n";
    for (int n : {1, 3, 5, 11}) {
        std::cout << "  N=" << n << ": "
                  << fmt(partialSum(Wave::Square, n, t)) << "\n";
    }
    double gibbs = maxPartialSum(Wave::Square, 50, 0.1, 0.001);
    std::cout << "  Gibbs (N=50, pico perto de t=0): " << fmt(gibbs)
              << " (overshoot de " << fmt((gibbs - 1.0) / 2.0 * 100.0)
              << "% do salto de 2)\n\n";

    // Convolução.
    Signal a = {1, 2, 3}, b = {0, 1, 0.5};
    Signal c = convolveLinear(a, b);
    std::cout << "Convolução [1,2,3] * [0,1,0.5] = [";
    for (size_t i = 0; i < c.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << fmt(c[i]);
    }
    std::cout << "]\n";
    std::cout << "  erro do teorema da convolução: "
              << fmtErr(convolutionTheoremError(a, b)) << "\n\n";

    // Laplace: tabela e numérica.
    std::cout << "Laplace (tabela | numérica):\n";
    struct LapCase {
        LaplaceFunc f;
        double a, s;
        const char* nome;
    };
    for (const auto& cs : std::vector<LapCase>{
             {LaplaceFunc::Exp, 2, 1, "L{e^(-2t)} em s=1"},
             {LaplaceFunc::Sin, 3, 0, "L{sin(3t)} em s=0"},
             {LaplaceFunc::Step, 0, 2, "L{1} em s=2"},
             {LaplaceFunc::Power, 1, 2, "L{t} em s=2"},
         }) {
        auto tab = laplaceTable(cs.f, cs.a, cs.s);
        double num = laplaceNumericAuto(cs.f, cs.a, cs.s);
        std::cout << "  " << cs.nome << ": " << fmt(*tab) << " | "
                  << fmt(num) << "\n";
    }
    std::cout << "\n";

    // Filtro: dois tons, 1 Hz + 20 Hz, fs = 100 Hz, N = 200.
    Signal dois = twoTone(1.0, 20.0, 200, 100.0);
    Signal pb = lowpass(dois, 100.0, 5.0);
    Signal pa = highpass(dois, 100.0, 5.0);
    std::cout << "Filtro (dois tons 1 Hz + 20 Hz, fs=100 Hz, N=200):\n";
    std::cout << "  antes:        amp 1 Hz = "
              << fmt(amplitudeAt(dois, 1.0, 100.0))
              << ", amp 20 Hz = " << fmt(amplitudeAt(dois, 20.0, 100.0))
              << "\n";
    std::cout << "  passa-baixas (corte 5 Hz): amp 1 Hz = "
              << fmt(amplitudeAt(pb, 1.0, 100.0))
              << ", amp 20 Hz = " << fmt(amplitudeAt(pb, 20.0, 100.0))
              << "\n";
    std::cout << "  passa-altas (corte 5 Hz):  amp 1 Hz = "
              << fmt(amplitudeAt(pa, 1.0, 100.0))
              << ", amp 20 Hz = " << fmt(amplitudeAt(pa, 20.0, 100.0))
              << "\n";
    std::cout << "  Butterworth ordem 2 (corte 5 Hz): |H(1 Hz)| = "
              << fmt(butterworthResponse(1.0, 5.0, 2))
              << ", |H(20 Hz)| = "
              << fmt(butterworthResponse(20.0, 5.0, 2)) << "\n\n";

    std::cout << "Web: ara323 serve  (http://127.0.0.1:3230)\n";
    return 0;
}

// --------------------------------------------------------- espectro
int cmdEspectro(const std::vector<std::string>& args) {
    auto flags = parseFlags(args);
    SignalKind kind = SignalKind::Sine;
    const std::string* s = flag(flags, "sinal");
    if (s != nullptr && !parseSignalKind(*s, kind)) {
        return fail("sinal desconhecido: " + *s);
    }
    double freq = 5.0, fs = 100.0;
    int n = 100;
    const std::string* f = flag(flags, "freq");
    if (f != nullptr && !readDouble(*f, freq)) return fail("freq invalida");
    const std::string* nn = flag(flags, "n");
    if (nn != nullptr && !readInt(*nn, n)) return fail("n invalido");
    const std::string* t = flag(flags, "taxa");
    if (t != nullptr && !readDouble(*t, fs)) return fail("taxa invalida");
    if (freq < 0.0) return fail("freq deve ser >= 0");
    if (n <= 0) return fail("n deve ser positivo");
    if (fs <= 0.0) return fail("taxa deve ser positiva");

    Signal x = makeSignal(kind, freq, static_cast<size_t>(n), fs);
    Spectrum X = spectrumOf(x);
    std::vector<double> mags = magnitude(X);
    std::vector<double> freqs = freqBins(x.size(), fs);
    double dom = dominantFrequency(x, fs);
    std::cout << "ARA 323 — espectro de " << signalKindName(kind)
              << " (freq=" << fmt(freq) << " Hz, N=" << n
              << ", fs=" << fmt(fs) << " Hz)\n";
    std::cout << "Frequência dominante: " << fmt(dom) << " Hz\n";
    std::cout << "Top 5 bins (freq Hz : magnitude):\n";
    std::vector<size_t> idx(mags.size());
    for (size_t i = 0; i < idx.size(); ++i) idx[i] = i;
    std::sort(idx.begin(), idx.end(), [&mags](size_t a, size_t b) {
        return mags[a] > mags[b];
    });
    int shown = 0;
    for (size_t k : idx) {
        if (k > x.size() / 2) continue;
        std::cout << "  " << fmt(freqs[k]) << " Hz : " << fmt(mags[k])
                  << "\n";
        if (++shown >= 5) break;
    }
    return 0;
}

// ------------------------------------------------------------ serie
int cmdSerie(const std::vector<std::string>& args) {
    auto flags = parseFlags(args);
    Wave w = Wave::Square;
    const std::string* o = flag(flags, "onda");
    if (o != nullptr && !parseWave(*o, w)) {
        return fail("onda desconhecida: " + *o);
    }
    int harm = 9;
    const std::string* h = flag(flags, "harmonicos");
    if (h != nullptr && !readInt(*h, harm)) {
        return fail("harmonicos invalido");
    }
    double t = kPi / 2.0;
    const std::string* tv = flag(flags, "t");
    if (tv != nullptr && !readDouble(*tv, t)) return fail("t invalido");
    if (harm < 1) return fail("harmonicos deve ser >= 1");

    std::cout << "ARA 323 — série de Fourier da onda " << waveName(w)
              << " (N=" << harm << " harmônicos, t=" << fmt(t) << ")\n";
    std::cout << "Coeficientes:\n";
    for (int n = 1; n <= std::min(harm, 9); ++n) {
        std::cout << "  a_" << n << " = " << fmt(coefA(w, n))
                  << ", b_" << n << " = " << fmt(coefB(w, n)) << "\n";
    }
    std::cout << "Soma parcial: " << fmt(partialSum(w, harm, t)) << "\n";
    std::cout << "Valor exato da onda: " << fmt(waveValue(w, t)) << "\n";
    return 0;
}

// ----------------------------------------------------------- laplace
int cmdLaplace(const std::vector<std::string>& args) {
    auto flags = parseFlags(args);
    const std::string* f = flag(flags, "funcao");
    if (f == nullptr) return fail("--funcao <nome> é obrigatório");
    LaplaceFunc func;
    if (!parseLaplaceFunc(*f, func)) {
        return fail("funcao desconhecida: " + *f);
    }
    double param = 1.0, s = 1.0;
    const std::string* pa = flag(flags, "param");
    if (pa != nullptr && !readDouble(*pa, param)) {
        return fail("param invalido");
    }
    const std::string* sv = flag(flags, "s");
    if (sv != nullptr && !readDouble(*sv, s)) return fail("s invalido");

    auto tab = laplaceTable(func, param, s);
    if (!tab.has_value()) {
        return fail("Laplace diverge ou nao existe aqui");
    }
    std::cout << "ARA 323 — Laplace de " << laplaceFuncName(func)
              << " (param=" << fmt(param) << ", s=" << fmt(s) << ")\n";
    std::cout << "Tabela: " << fmt(*tab) << "\n";
    try {
        std::cout << "Numérica (Simpson): "
                  << fmt(laplaceNumericAuto(func, param, s)) << "\n";
    } catch (const std::exception& e) {
        std::cout << "Numérica: " << e.what() << "\n";
    }
    return 0;
}

// -------------------------------------------------------- convolucao
bool parseList(const std::string& s, Signal& out) {
    out.clear();
    size_t start = 0;
    while (start <= s.size()) {
        size_t comma = s.find(',', start);
        std::string part = s.substr(
            start, comma == std::string::npos ? std::string::npos
                                              : comma - start);
        double v = 0.0;
        if (part.empty() || !readDouble(part, v)) return false;
        out.push_back(v);
        if (comma == std::string::npos) break;
        start = comma + 1;
    }
    return !out.empty();
}

int cmdConvolucao(const std::vector<std::string>& args) {
    auto flags = parseFlags(args);
    const std::string* a = flag(flags, "a");
    const std::string* b = flag(flags, "b");
    if (a == nullptr || b == nullptr) {
        return fail("--a 1,2,3 --b 0,1,0.5 são obrigatórios");
    }
    Signal av, bv;
    if (!parseList(*a, av) || !parseList(*b, bv)) {
        return fail("listas invalidas (use --a 1,2,3 --b 0,1,0.5)");
    }
    Signal out = convolveLinear(av, bv);
    std::cout << "ARA 323 — convolução linear\n[";
    for (size_t i = 0; i < out.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << fmt(out[i]);
    }
    std::cout << "]\n";
    std::cout << "Erro do teorema da convolução: "
              << fmtErr(convolutionTheoremError(av, bv)) << "\n";
    return 0;
}

// ------------------------------------------------------------ filtro
int cmdFiltro(const std::vector<std::string>& args) {
    auto flags = parseFlags(args);
    double fc = 5.0;
    const std::string* c = flag(flags, "corte");
    if (c != nullptr && !readDouble(*c, fc)) return fail("corte invalido");
    std::string tipo = "baixo";
    const std::string* t = flag(flags, "tipo");
    if (t != nullptr) tipo = *t;
    if (tipo != "baixo" && tipo != "alto") {
        return fail("tipo deve ser baixo ou alto");
    }
    if (fc <= 0.0) return fail("corte deve ser positivo");

    Signal dois = twoTone(1.0, 20.0, 200, 100.0);
    Signal out = (tipo == "baixo") ? lowpass(dois, 100.0, fc)
                                   : highpass(dois, 100.0, fc);
    std::cout << "ARA 323 — filtro passa-" << tipo << " (corte " << fmt(fc)
              << " Hz), dois tons 1 Hz + 20 Hz\n";
    std::cout << "  antes:  amp 1 Hz = " << fmt(amplitudeAt(dois, 1.0, 100.0))
              << ", amp 20 Hz = " << fmt(amplitudeAt(dois, 20.0, 100.0))
              << "\n";
    std::cout << "  depois: amp 1 Hz = " << fmt(amplitudeAt(out, 1.0, 100.0))
              << ", amp 20 Hz = " << fmt(amplitudeAt(out, 20.0, 100.0))
              << "\n";
    return 0;
}

// ------------------------------------------------------------- serve
int cmdServe(const std::vector<std::string>& args) {
    int port = 3230;
    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--port") {
            if (i + 1 >= args.size() || !readInt(args[i + 1], port)) {
                return fail("porta invalida");
            }
            ++i;
        } else {
            return fail("argumento desconhecido: " + args[i]);
        }
    }
    if (port <= 0 || port >= 65536) return fail("porta invalida");
    return serve(port);
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.empty()) return cmdDemo();
    const std::string& cmd = args[0];
    std::vector<std::string> rest(args.begin() + 1, args.end());
    if (cmd == "--version") {
        std::cout << "ARA 323 " << kVersion << "\n";
        return 0;
    }
    if (cmd == "--help" || cmd == "-h") {
        std::cout << usage();
        return 0;
    }
    if (cmd == "demo") return cmdDemo();
    if (cmd == "espectro") return cmdEspectro(rest);
    if (cmd == "serie") return cmdSerie(rest);
    if (cmd == "laplace") return cmdLaplace(rest);
    if (cmd == "convolucao") return cmdConvolucao(rest);
    if (cmd == "filtro") return cmdFiltro(rest);
    if (cmd == "serve") return cmdServe(rest);
    std::cout << "erro: comando desconhecido: " << cmd << "\n";
    std::cout << usage();
    return 2;
}
