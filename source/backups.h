#pragma once
#include <functional>
#include <string>
#include <vector>

struct Backup { std::string path, label, name; };

// Busca copias de SaveMii: <raiz>/<juego>/<ranura> y <raiz>/batch/<fecha>/<juego>/<ranura>
std::vector<Backup> listBackups(const std::string& root);

// Comprime una carpeta. keepGoing() se consulta a menudo para poder cancelar.
bool zipFolder(const std::string& folder, const std::string& zipPath,
               const std::function<bool()>& keepGoing, std::string& error);
