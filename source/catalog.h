#pragma once
#include <string>
#include <vector>

struct Copy { std::string game, detail; int source; std::string id; };
// id: identificador del juego (16 cifras hexadecimales) o vacio si no se conoce
struct Game { std::string title; std::vector<Copy> copies; std::string id; };

// Agrupa las copias por juego, respetando el orden en que llegan
std::vector<Game> groupByGame(const std::vector<Copy>& copies);
// Separa "Juego - ranura 0 - 20261216-071655.zip" en juego y detalle
Copy parseRemote(const std::string& fileName, int source);
