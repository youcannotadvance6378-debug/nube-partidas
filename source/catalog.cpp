#include "catalog.h"

std::vector<Game> groupByGame(const std::vector<Copy>& copies) {
    std::vector<Game> games;
    for (const auto& c : copies) {
        size_t i = 0;
        while (i < games.size() && games[i].title != c.game) ++i;
        if (i == games.size()) games.push_back({c.game, {}, ""});
        games[i].copies.push_back(c);
        if (games[i].id.empty()) games[i].id = c.id;
    }
    return games;
}

Copy parseRemote(const std::string& fileName, int source) {
    std::string n = fileName;
    if (n.size() > 4 && n.compare(n.size() - 4, 4, ".zip") == 0) n.resize(n.size() - 4);
    // "lote" y "ranura" son los nombres que usaban las versiones anteriores
    size_t cut = std::string::npos;
    for (const char* mark : {" - batch ", " - lote ", " - slot ", " - ranura "})
        if (cut == std::string::npos) cut = n.rfind(mark);
    if (cut == std::string::npos) return {n, n, source, ""};
    std::string detail = n.substr(cut + 3);
    // La fecha final AAAAMMDD-HHMMSS se muestra como DD/MM/AAAA HH:MM
    size_t d = detail.rfind(" - ");
    if (d != std::string::npos && detail.size() - d - 3 == 15 && detail[d + 11] == '-') {
        std::string t = detail.substr(d + 3);
        detail = detail.substr(0, d) + "   " + t.substr(6, 2) + "/" + t.substr(4, 2) + "/" + t.substr(0, 4) +
                 " " + t.substr(9, 2) + ":" + t.substr(11, 2);
    }
    return {n.substr(0, cut), detail, source, ""};
}
