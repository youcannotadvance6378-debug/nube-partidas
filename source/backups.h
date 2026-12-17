#pragma once
#include <functional>
#include <string>
#include <vector>

struct Backup { std::string path, label, name, game, detail, id; };

// Busca copias de SaveMii: <raiz>/<juego>/<ranura> y <raiz>/batch/<fecha>/<juego>/<ranura>
std::vector<Backup> listBackups(const std::string& root);

// Extrae un ZIP de SaveMii a una ranura libre del juego, sin sobrescribir nada.
// temp debe estar en la misma unidad que root. En slotPath devuelve donde quedo.
bool restoreToFreeSlot(const std::string& zipPath, const std::string& root, const std::string& temp,
                       const std::function<bool()>& keepGoing, std::string& slotPath, std::string& error);

// Comprime una carpeta. keepGoing() se consulta a menudo para poder cancelar.
// fingerprint identifica el contenido, para no subir dos veces la misma copia
bool zipFolder(const std::string& folder, const std::string& zipPath,
               const std::function<bool()>& keepGoing, std::string& error,
               std::string* fingerprint = nullptr);
