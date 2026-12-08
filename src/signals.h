// | Geradores de sinais determinísticos.
//
// Todos os sinais são amostras x[n], n = 0..N-1, à taxa fs (Hz):
// o instante da amostra n é t = n / fs. O ruído usa um gerador
// com semente fixa, para ser reproduzível.
#pragma once

#include <string>

#include "complex.h"

namespace ara323 {

enum class SignalKind { Sine, Square, Sawtooth, Triangle, Chirp, Noise };

// Nomes aceitos na CLI e na API (em inglês, sem acento).
std::string signalKindName(SignalKind k);
bool parseSignalKind(const std::string& s, SignalKind& out);

// Lista de sinais disponíveis (nome, descrição em pt-BR).
std::vector<std::pair<std::string, std::string>> allSignals();

// Seno: sin(2 pi f t).
Signal sine(double freq, size_t n, double fs);

// Onda quadrada: +1 quando sin >= 0, -1 caso contrário.
Signal square(double freq, size_t n, double fs);

// Dente de serra: de -1 a +1, linear.
Signal sawtooth(double freq, size_t n, double fs);

// Onda triangular: pico 1 em t = 0, vale -1 nos extremos.
Signal triangle(double freq, size_t n, double fs);

// Chirp linear de f0 até f1 ao longo das N amostras.
Signal chirp(double f0, double f1, size_t n, double fs);

// Ruído branco uniforme em [-1, 1], semente fixa 42 por padrão.
Signal noise(size_t n, unsigned seed = 42);

// Dois tons somados: sin(2 pi f1 t) + sin(2 pi f2 t).
Signal twoTone(double f1, double f2, size_t n, double fs);

// Gera um sinal pelo nome, com frequência e taxa dadas.
Signal makeSignal(SignalKind kind, double freq, size_t n, double fs);

}  // namespace ara323
