// | Codificação JSON manual (sem biblioteca externa).
#pragma once

#include <string>
#include <vector>

#include "complex.h"

namespace ara323 {

// Escapa uma string para JSON (aspas, barra invertida, controles).
std::string jsonEscape(const std::string& s);

// Formata um número como JSON: 4 em vez de 4.0 quando inteiro.
std::string fmtNum(double x);

// Junta strings com um separador.
std::string join(const std::string& sep,
                 const std::vector<std::string>& parts);

// Lista de números em JSON.
std::string jsonDoubles(const std::vector<double>& xs);

// Lista de strings em JSON.
std::string jsonStrings(const std::vector<std::string>& xs);

}  // namespace ara323
