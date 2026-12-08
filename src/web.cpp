// | Servidor web local (só stdlib + sockets POSIX).
#include "web.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <cstring>
#include <iostream>
#include <thread>
#include <vector>

#include "convolution.h"
#include "fft.h"
#include "filters.h"
#include "json.h"
#include "laplace.h"
#include "series.h"
#include "signals.h"
#include "svg.h"

namespace ara323 {

namespace {

// ---------------------------------------------------------------- HTML
const char* kIndexHtml = R"HTML(<!doctype html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ARA 323 · Transformadas de Fourier</title>
<style>
*{box-sizing:border-box}
body{margin:0;background:#14101f;color:#e9e2f5;font-family:Inter,ui-sans-serif,system-ui,Arial,sans-serif}
header{padding:28px 32px 0}
header small{color:#a78bfa;letter-spacing:2px;font-weight:800;font-size:11px}
h1{font-family:Georgia,serif;font-size:40px;margin:8px 0 4px}
h1 em{color:#c9a9e9;font-style:normal}
p.sub{color:#9e8db2;margin:0 0 24px}
main{padding:0 32px 32px;max-width:1100px}
.card{background:#1e1830;border:1px solid #352b4d;border-radius:16px;padding:20px;margin-bottom:18px}
.card h2{margin:0 0 12px;font-size:18px;color:#d8c8f5}
button{background:#7c4dff;color:#fff;border:0;border-radius:9px;padding:11px 16px;font-weight:700;cursor:pointer}
button:hover{background:#6a3df0}
button.secondary{background:#2e2547;color:#d8c8f5}
select,input{background:#14101f;border:1px solid #453a5e;color:#e9e2f5;border-radius:9px;padding:10px 12px}
pre{background:#100c1a;border:1px solid #352b4d;border-radius:12px;padding:16px;overflow:auto;font-size:13px;line-height:1.5;min-height:60px}
img.graph{width:100%;max-width:640px;border-radius:12px}
footer{color:#6b5f80;font-size:12px;padding:0 32px 28px}
</style>
</head>
<body>
<header>
<small>ARA 323 · FOURIER AGENT · 1.0</small>
<h1>O mundo é <em>uma soma de senos.</em></h1>
<p class="sub">Escolha um sinal e veja o espectro: a FFT decompõe a onda nas frequências que a formam.</p>
</header>
<main>
<section class="card">
<h2>Sinal</h2>
<p>
<select id="sinal">
<option value="seno" selected>Seno</option>
<option value="quadrada">Onda quadrada</option>
<option value="serra">Dente de serra</option>
<option value="triangulo">Onda triangular</option>
<option value="chirp">Chirp</option>
<option value="ruido">Ruído</option>
</select>
<label>freq (Hz) <input id="freq" type="number" value="5" step="1" style="width:80px"></label>
<label>N <input id="n" type="number" value="100" step="1" style="width:80px"></label>
<label>taxa (Hz) <input id="taxa" type="number" value="100" step="1" style="width:80px"></label>
<button onclick="espectro()">Espectro</button>
<button class="secondary" onclick="onda()">Onda no tempo</button>
</p>
<img class="graph" id="grafico" src="/api/espectro.svg?sinal=seno&amp;freq=5&amp;n=100&amp;taxa=100" alt="Espectro do sinal">
</section>
<section class="card">
<h2>Série de Fourier</h2>
<p>
<select id="onda">
<option value="quadrada" selected>Onda quadrada</option>
<option value="serra">Dente de serra</option>
<option value="triangulo">Onda triangular</option>
</select>
<label>harmônicos <input id="harm" type="number" value="9" step="2" min="1" style="width:80px"></label>
<button onclick="serie()">Desenhar a série</button>
</p>
</section>
<section class="card">
<h2>Resultado (JSON)</h2>
<pre id="out">Clique em "Espectro" para ver a solução.</pre>
</section>
<section class="card">
<h2>API</h2>
<pre>GET /api/sinais
GET /api/espectro?sinal=seno&amp;freq=5&amp;n=100&amp;taxa=100
GET /api/espectro.svg?sinal=seno&amp;freq=5&amp;n=100&amp;taxa=100
GET /api/onda.svg?sinal=quadrada&amp;freq=1&amp;n=200&amp;taxa=100
GET /api/serie.svg?onda=quadrada&amp;harmonicos=9
GET /api/laplace?funcao=exp&amp;param=2&amp;s=1
GET /api/convolucao?a=1,2,3&amp;b=0,1,0.5</pre>
</section>
</main>
<footer>ARA 323 · transformadas de Fourier em C++ · rode local: ./ara323 serve</footer>
<script>
function q(){return 'sinal='+document.getElementById('sinal').value+'&freq='+document.getElementById('freq').value+'&n='+document.getElementById('n').value+'&taxa='+document.getElementById('taxa').value;}
async function espectro(){
  document.getElementById('grafico').src='/api/espectro.svg?'+q();
  const r=await fetch('/api/espectro?'+q());
  document.getElementById('out').textContent=await r.text();
}
async function onda(){
  document.getElementById('grafico').src='/api/onda.svg?'+q();
  const r=await fetch('/api/espectro?'+q());
  document.getElementById('out').textContent=await r.text();
}
function serie(){
  document.getElementById('grafico').src='/api/serie.svg?onda='+document.getElementById('onda').value+'&harmonicos='+document.getElementById('harm').value;
}
</script>
</body>
</html>
)HTML";

// ------------------------------------------------------- utilidades
std::string urlDecode(const std::string& s) {
    std::string out;
    auto hexVal = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size() &&
            hexVal(s[i + 1]) >= 0 && hexVal(s[i + 2]) >= 0) {
            out += static_cast<char>(hexVal(s[i + 1]) * 16 +
                                     hexVal(s[i + 2]));
            i += 2;
        } else if (s[i] == '+') {
            out += ' ';
        } else {
            out += s[i];
        }
    }
    return out;
}

std::pair<std::string, std::vector<std::pair<std::string, std::string>>>
parsePath(const std::string& raw) {
    std::string path = raw;
    std::vector<std::pair<std::string, std::string>> query;
    size_t q = raw.find('?');
    if (q != std::string::npos) {
        path = raw.substr(0, q);
        std::string qs = raw.substr(q + 1);
        size_t start = 0;
        while (start <= qs.size()) {
            size_t amp = qs.find('&', start);
            std::string pair =
                qs.substr(start, amp == std::string::npos
                                     ? std::string::npos
                                     : amp - start);
            if (!pair.empty()) {
                size_t eq = pair.find('=');
                std::string k = urlDecode(pair.substr(0, eq));
                std::string v = (eq == std::string::npos)
                                    ? ""
                                    : urlDecode(pair.substr(eq + 1));
                query.push_back({k, v});
            }
            if (amp == std::string::npos) break;
            start = amp + 1;
        }
    }
    return {path, query};
}

const std::string* lookupQ(
    const std::vector<std::pair<std::string, std::string>>& query,
    const std::string& key) {
    for (const auto& kv : query) {
        if (kv.first == key) return &kv.second;
    }
    return nullptr;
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

bool parseDoubles(const std::string& s, std::vector<double>& out) {
    out.clear();
    size_t start = 0;
    while (start <= s.size()) {
        size_t comma = s.find(',', start);
        std::string part = s.substr(
            start, comma == std::string::npos ? std::string::npos
                                              : comma - start);
        if (part.empty()) return false;
        double v = 0.0;
        if (!readDouble(part, v)) return false;
        out.push_back(v);
        if (comma == std::string::npos) break;
        start = comma + 1;
    }
    return !out.empty();
}

Response jsonError(int status, const std::string& msg) {
    return {status, "application/json",
            "{\"error\":" + jsonEscape(msg) + "}"};
}

// Parâmetros de sinal da query, com padrões.
struct SignalParams {
    SignalKind kind = SignalKind::Sine;
    double freq = 5.0;
    int n = 100;
    double fs = 100.0;
};

bool parseSignalParams(
    const std::vector<std::pair<std::string, std::string>>& query,
    SignalParams& p, std::string& err, bool requireSinal = false) {
    const std::string* s = lookupQ(query, "sinal");
    if (s == nullptr && requireSinal) {
        err = "parametro 'sinal' obrigatorio";
        return false;
    }
    if (s != nullptr) {
        if (!parseSignalKind(*s, p.kind)) {
            err = "sinal desconhecido: " + *s;
            return false;
        }
    }
    const std::string* f = lookupQ(query, "freq");
    if (f != nullptr && !readDouble(*f, p.freq)) {
        err = "freq invalida";
        return false;
    }
    const std::string* n = lookupQ(query, "n");
    if (n != nullptr && !readInt(*n, p.n)) {
        err = "n invalido";
        return false;
    }
    const std::string* t = lookupQ(query, "taxa");
    if (t != nullptr && !readDouble(*t, p.fs)) {
        err = "taxa invalida";
        return false;
    }
    if (p.freq < 0.0) { err = "freq deve ser >= 0"; return false; }
    if (p.n <= 0) { err = "n deve ser positivo"; return false; }
    if (p.fs <= 0.0) { err = "taxa deve ser positiva"; return false; }
    return true;
}

// ------------------------------------------------------------ rotas
Response sinaisRoute() {
    std::vector<std::string> items;
    for (const auto& kv : allSignals()) {
        items.push_back("{\"nome\":" + jsonEscape(kv.first) +
                        ",\"desc\":" + jsonEscape(kv.second) + "}");
    }
    return {200, "application/json",
            "{\"sinais\":[" + join(",", items) + "]}"};
}

Response espectroRoute(
    const std::vector<std::pair<std::string, std::string>>& query) {
    SignalParams p;
    std::string err;
    if (!parseSignalParams(query, p, err, true)) return jsonError(400, err);
    Signal x = makeSignal(p.kind, p.freq, static_cast<size_t>(p.n), p.fs);
    Spectrum X = spectrumOf(x);
    std::vector<double> mags = magnitude(X);
    std::vector<double> freqs = freqBins(x.size(), p.fs);
    double dom = dominantFrequency(x, p.fs);
    std::vector<std::string> bins;
    for (size_t k = 0; k < freqs.size(); ++k) {
        bins.push_back("{\"f\":" + fmtNum(freqs[k]) +
                       ",\"mag\":" + fmtNum(mags[k]) + "}");
    }
    std::string body =
        "{\"sinal\":" + jsonEscape(signalKindName(p.kind)) +
        ",\"freq\":" + fmtNum(p.freq) +
        ",\"n\":" + std::to_string(p.n) +
        ",\"taxa\":" + fmtNum(p.fs) +
        ",\"dominante\":" + fmtNum(dom) +
        ",\"bins\":[" + join(",", bins) + "]}";
    return {200, "application/json", body};
}

Response espectroSvgRoute(
    const std::vector<std::pair<std::string, std::string>>& query) {
    SignalParams p;
    std::string err;
    if (!parseSignalParams(query, p, err, true)) return jsonError(400, err);
    Signal x = makeSignal(p.kind, p.freq, static_cast<size_t>(p.n), p.fs);
    Spectrum X = spectrumOf(x);
    std::vector<double> mags = magnitude(X);
    std::vector<double> freqs = freqBins(x.size(), p.fs);
    return {200, "image/svg+xml", plotSpectrum(freqs, mags)};
}

Response ondaSvgRoute(
    const std::vector<std::pair<std::string, std::string>>& query) {
    SignalParams p;
    p.freq = 1.0;
    p.n = 200;
    std::string err;
    if (!parseSignalParams(query, p, err, true)) return jsonError(400, err);
    Signal x = makeSignal(p.kind, p.freq, static_cast<size_t>(p.n), p.fs);
    return {200, "image/svg+xml", plotWaveform(x, p.fs)};
}

Response serieSvgRoute(
    const std::vector<std::pair<std::string, std::string>>& query) {
    Wave w = Wave::Square;
    const std::string* o = lookupQ(query, "onda");
    if (o != nullptr && !parseWave(*o, w)) {
        return jsonError(400, "onda desconhecida: " + *o);
    }
    std::vector<int> harm = {1, 3, 5, 9};
    const std::string* h = lookupQ(query, "harmonicos");
    if (h != nullptr) {
        std::vector<double> vals;
        if (!parseDoubles(*h, vals)) {
            return jsonError(400, "harmonicos invalido");
        }
        if (vals.size() == 1) {
            int top = static_cast<int>(vals[0]);
            if (top < 1) return jsonError(400, "harmonicos invalido");
            harm = {1, 3, 5, top};
            std::sort(harm.begin(), harm.end());
            harm.erase(std::unique(harm.begin(), harm.end()),
                       harm.end());
        } else {
            harm.clear();
            for (double v : vals) {
                if (v < 1) return jsonError(400, "harmonicos invalido");
                harm.push_back(static_cast<int>(v));
            }
            if (harm.size() > 6) harm.resize(6);
        }
    }
    return {200, "image/svg+xml", plotSeries(w, harm)};
}

Response laplaceRoute(
    const std::vector<std::pair<std::string, std::string>>& query) {
    const std::string* f = lookupQ(query, "funcao");
    if (f == nullptr) {
        return jsonError(400, "parametro 'funcao' obrigatorio");
    }
    LaplaceFunc func;
    if (!parseLaplaceFunc(*f, func)) {
        return jsonError(400, "funcao desconhecida: " + *f);
    }
    double param = 1.0, s = 1.0;
    const std::string* pa = lookupQ(query, "param");
    if (pa != nullptr && !readDouble(*pa, param)) {
        return jsonError(400, "param invalido");
    }
    const std::string* sv = lookupQ(query, "s");
    if (sv != nullptr && !readDouble(*sv, s)) {
        return jsonError(400, "s invalido");
    }
    auto table = laplaceTable(func, param, s);
    if (!table.has_value()) {
        return jsonError(400, "Laplace diverge ou nao existe aqui");
    }
    std::string numeric = "null";
    try {
        numeric = fmtNum(laplaceNumericAuto(func, param, s));
    } catch (...) {
        numeric = "null";
    }
    std::string body =
        "{\"funcao\":" + jsonEscape(laplaceFuncName(func)) +
        ",\"param\":" + fmtNum(param) + ",\"s\":" + fmtNum(s) +
        ",\"tabela\":" + fmtNum(*table) + ",\"numerica\":" + numeric + "}";
    return {200, "application/json", body};
}

Response convolucaoRoute(
    const std::vector<std::pair<std::string, std::string>>& query) {
    const std::string* a = lookupQ(query, "a");
    const std::string* b = lookupQ(query, "b");
    if (a == nullptr || b == nullptr) {
        return jsonError(400, "parametros 'a' e 'b' obrigatorios");
    }
    std::vector<double> av, bv;
    if (!parseDoubles(*a, av) || !parseDoubles(*b, bv)) {
        return jsonError(400, "listas invalidas (use a=1,2,3)");
    }
    Signal out = convolveLinear(av, bv);
    return {200, "application/json",
            "{\"a\":" + jsonDoubles(av) +
            ",\"b\":" + jsonDoubles(bv) +
            ",\"resultado\":" + jsonDoubles(out) + "}"};
}

Response route(const std::string& path,
               const std::vector<std::pair<std::string, std::string>>& query) {
    if (path == "/") {
        return {200, "text/html; charset=utf-8", std::string(kIndexHtml)};
    }
    if (path == "/api/sinais") return sinaisRoute();
    if (path == "/api/espectro") return espectroRoute(query);
    if (path == "/api/espectro.svg") return espectroSvgRoute(query);
    if (path == "/api/onda.svg") return ondaSvgRoute(query);
    if (path == "/api/serie.svg") return serieSvgRoute(query);
    if (path == "/api/laplace") return laplaceRoute(query);
    if (path == "/api/convolucao") return convolucaoRoute(query);
    return jsonError(404, "rota desconhecida");
}

std::string reason(int status) {
    switch (status) {
        case 200: return "OK";
        case 400: return "Bad Request";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        default: return "OK";
    }
}

void handleConnection(int fd) {
    char buf[8192];
    ssize_t got = recv(fd, buf, sizeof(buf) - 1, 0);
    if (got <= 0) return;
    buf[got] = '\0';
    std::string req(buf);
    size_t eol = req.find("\r\n");
    std::string line = (eol == std::string::npos) ? req : req.substr(0, eol);
    // Divide a linha: MÉTODO caminho HTTP/1.1
    size_t sp1 = line.find(' ');
    size_t sp2 = (sp1 == std::string::npos)
                     ? std::string::npos
                     : line.find(' ', sp1 + 1);
    Response r;
    if (sp1 == std::string::npos || sp2 == std::string::npos) {
        r = jsonError(400, "requisicao invalida");
    } else {
        r = handleRequest(line.substr(0, sp1),
                          line.substr(sp1 + 1, sp2 - sp1 - 1));
    }
    std::string resp = "HTTP/1.1 " + std::to_string(r.status) + " " +
                       reason(r.status) + "\r\nContent-Type: " +
                       r.contentType +
                       "\r\nContent-Length: " +
                       std::to_string(r.body.size()) +
                       "\r\nConnection: close\r\n\r\n" + r.body;
    size_t sent = 0;
    while (sent < resp.size()) {
        ssize_t n = send(fd, resp.data() + sent, resp.size() - sent, 0);
        if (n <= 0) break;
        sent += static_cast<size_t>(n);
    }
}

}  // namespace

Response handleRequest(const std::string& method,
                       const std::string& rawPath) {
    if (method != "GET") {
        return {405, "text/plain; charset=utf-8",
                "Metodo nao permitido"};
    }
    auto parsed = parsePath(rawPath);
    return route(parsed.first, parsed.second);
}

int serve(int port) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        std::cerr << "ARA 323: nao foi possivel criar o socket\n";
        return 1;
    }
    int opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port));
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        std::cerr << "ARA 323: nao foi possivel ouvir na porta " << port
                  << "\n";
        close(sock);
        return 1;
    }
    if (listen(sock, 16) != 0) {
        std::cerr << "ARA 323: listen falhou\n";
        close(sock);
        return 1;
    }
    std::cout << "ARA 323 — servidor em http://127.0.0.1:" << port
              << "\nPressione Ctrl+C para encerrar.\n";
    while (true) {
        int conn = accept(sock, nullptr, nullptr);
        if (conn < 0) continue;
        std::thread([conn]() {
            handleConnection(conn);
            close(conn);
        }).detach();
    }
    close(sock);
    return 0;
}

}  // namespace ara323
