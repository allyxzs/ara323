// | Servidor web local (só a biblioteca padrão + sockets POSIX).
//
// Rotas:
// * GET / — página HTML com seletores e gráficos SVG
// * GET /api/sinais — sinais disponíveis em JSON
// * GET /api/espectro?sinal=seno&freq=5&n=100&taxa=100 — espectro em JSON
// * GET /api/espectro.svg?sinal=... — espectro em SVG
// * GET /api/onda.svg?sinal=quadrada — onda no tempo em SVG
// * GET /api/serie.svg?onda=quadrada&harmonicos=9 — série de Fourier em SVG
// * GET /api/laplace?funcao=exp&param=2&s=1 — Laplace em JSON
// * GET /api/convolucao?a=1,2,3&b=0,1,0.5 — convolução em JSON
//
// A função handleRequest é pura e testável; o loop de accept vive
// em serve().
#pragma once

#include <string>

namespace ara323 {

// Resposta HTTP: status, content-type e corpo.
struct Response {
    int status;
    std::string contentType;
    std::string body;
};

// Atende uma requisição sem tocar em rede (parte testável).
Response handleRequest(const std::string& method,
                       const std::string& rawPath);

// Sobe o servidor em 127.0.0.1:porta e serve para sempre.
int serve(int port);

}  // namespace ara323
