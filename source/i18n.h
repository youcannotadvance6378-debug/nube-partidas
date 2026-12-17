#pragma once
#include <string>

enum Language { ES, EN, PT, FR, DE, IT, NL, RU, JA, ZH, ZHT, KO, LANGUAGES };

void setLanguage(int language);
int language();
const char* languageName(int i);
// Traduce un texto escrito en espanol; si no esta en la tabla, lo devuelve igual
std::string tr(const std::string& text);
// Igual, rellenando {n} y {total}
std::string tr(const std::string& text, int n, int total = 0);
// Traduce "slot 0" o "lote X ranura 1"
std::string localDetail(const std::string& detail);
