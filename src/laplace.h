// | Transformada de Laplace.
//
// Dois caminhos: a tabela de fórmulas fechadas e a integração
// numérica (Simpson) de e^(-s t) f(t). A numérica concorda com
// a tabela dentro de 1e-4 nos casos testados — inclusive para
// sin(a t) em s = 0, onde o limite superior é escolhido para
// que o termo de borda cos(aT) se anule (T = período x (K+1/4)).
#pragma once

#include <functional>
#include <optional>
#include <string>

namespace ara323 {

enum class LaplaceFunc { Exp, Sin, Cos, Step, Power };

std::string laplaceFuncName(LaplaceFunc f);
bool parseLaplaceFunc(const std::string& s, LaplaceFunc& out);

// Valor de f(t) no domínio do tempo:
// Exp: e^(-a t); Sin: sin(a t); Cos: cos(a t);
// Step: 1; Power: t^a (a inteiro >= 0).
double laplaceFuncValue(LaplaceFunc f, double a, double t);

// Fórmula fechada L{f}(s); nullopt quando não existe ou diverge
// (por exemplo, degrau com s <= 0).
std::optional<double> laplaceTable(LaplaceFunc f, double a, double s);

// Integral numérica (Simpson) de e^(-s t) f(t) em [0, T],
// com steps intervalos (par). T e steps são responsabilidade
// de quem chama; veja laplaceNumericAuto.
double laplaceNumeric(LaplaceFunc f, double a, double s, double T,
                      int steps);

// Escolhe T e o passo sozinha: para s > 0, T cobre a cauda
// exponencial; para s = 0 e funções senoidais, T é múltiplo
// do período com o termo de borda anulado. Lança
// std::invalid_argument quando a integral diverge (s = 0
// para exp, degrau e potência).
double laplaceNumericAuto(LaplaceFunc f, double a, double s);

}  // namespace ara323
