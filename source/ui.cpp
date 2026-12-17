#include "ui.h"
#include "i18n.h"

namespace {
const SDL_Color BG{18, 22, 34, 255}, PANEL{30, 36, 54, 255}, SELECT{80, 156, 255, 255},
    WHITE{240, 243, 250, 255}, GREY{150, 158, 178, 255}, DARK{10, 12, 20, 255};
const SDL_Color TILES[] = {{214, 84, 84, 255}, {224, 145, 52, 255}, {76, 166, 106, 255},
                           {56, 148, 176, 255}, {112, 108, 204, 255}, {182, 88, 160, 255}};
const SDL_Rect TAB_SD{760, 18, 230, 52}, TAB_DRIVE{1006, 18, 230, 52};
const SDL_Rect ACTION{836, 640, 400, 60}, BACK{44, 640, 240, 60}, ALL{856, 630, 380, 50};
const SDL_Rect LANG{470, 18, 250, 52};

SDL_Rect optionRect(int i) { return {214 + (i % 3) * 290, 240 + (i / 3) * 70, 272, 58}; }

SDL_Rect cardRect(int slot) {
    return {44 + (slot % Ui::COLUMNS) * 302, 104 + (slot / Ui::COLUMNS) * 266, 286, 250};
}
SDL_Rect rowRect(int slot) { return {344, 174 + slot * 74, 892, 64}; }

bool inside(const SDL_Rect& a, int x, int y) {
    return x >= a.x && x < a.x + a.w && y >= a.y && y < a.y + a.h;
}

// Color estable para cada juego
SDL_Color tileColor(const std::string& s) {
    unsigned h = 0;
    for (unsigned char c : s) h = h * 31 + c;
    return TILES[h % 6];
}

size_t charLength(unsigned char c) { return c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; }

// Iniciales de las dos primeras palabras
std::string initials(const std::string& s) {
    std::string out;
    int words = 0;
    for (size_t i = 0; i < s.size() && words < 2; ++i) {
        if (s[i] == ' ' || (i && s[i - 1] != ' ')) continue;
        unsigned char c = s[i];
        if (c < 0x80 && !isalnum(c)) continue;
        out += s.substr(i, charLength(c));
        ++words;
    }
    return out;
}

std::string plural(size_t n) { return tr(n == 1 ? "{n} copia" : "{n} copias", n); }
}

bool Ui::init(SDL_Renderer* renderer, const std::vector<Font>& sources) {
    r = renderer;
    const int points[4] = {22, 28, 40, 80};
    for (const auto& source : sources) {
        if (!source.data) continue;
        FontSet set{};
        bool ok = true;
        for (int i = 0; i < 4; ++i)
            ok &= (set.size[i] = TTF_OpenFontRW(SDL_RWFromConstMem(source.data, source.size), 1, points[i])) != nullptr;
        if (ok) sets.push_back(set);
    }
    return !sets.empty();
}

// Primera fuente que tiene todas las letras, empezando por la del idioma elegido
TTF_Font* Ui::fontFor(const std::string& s, int font) {
    int count = sets.size(), start = preferred < count ? preferred : 0;
    for (int k = 0; k < count; ++k) {
        TTF_Font* f = sets[(start + k) % count].size[font];
        bool all = true;
        for (size_t i = 0; i < s.size() && all;) {
            unsigned char c = s[i];
            size_t len = charLength(c);
            unsigned code = len == 1 ? c : c & (0x7F >> len);
            for (size_t j = 1; j < len && i + j < s.size(); ++j) code = code << 6 | (s[i + j] & 0x3F);
            i += len;
            if (code < 0x10000) all = TTF_GlyphIsProvided(f, code);
        }
        if (all) return f;
    }
    return sets[start].size[font];
}

void Ui::quit() {
    for (auto& t : cache) SDL_DestroyTexture(t.second.texture);
    cache.clear();
    for (auto& i : icons) if (i.second) SDL_DestroyTexture(i.second);
    icons.clear();
    for (auto& set : sets)
        for (auto& f : set.size) TTF_CloseFont(f);
    sets.clear();
}

void Ui::setIcon(const std::string& id, const void* rgba, int w, int h) {
    SDL_Texture* t = nullptr;
    if (rgba) {
        t = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h);
        if (t) {
            SDL_UpdateTexture(t, nullptr, rgba, w * 4);
            SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
        }
    }
    if (icons[id]) SDL_DestroyTexture(icons[id]);
    icons[id] = t;
}

// Dibuja el icono cuadrado y centrado dentro del area
bool Ui::drawIcon(const std::string& id, SDL_Rect area) {
    auto found = icons.find(id);
    if (found == icons.end() || !found->second) return false;
    int side = area.w < area.h ? area.w : area.h;
    SDL_Rect to{area.x + (area.w - side) / 2, area.y + (area.h - side) / 2, side, side};
    SDL_RenderCopy(r, found->second, nullptr, &to);
    return true;
}

void Ui::fill(SDL_Rect rect, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(r, &rect);
}

Ui::Text Ui::render(const std::string& s, int font, SDL_Color color) {
    std::string key = std::to_string(preferred) + ":" + std::to_string(font) + ":" + std::to_string(color.r * 65536 + color.g * 256 + color.b) + ":" + s;
    auto found = cache.find(key);
    if (found != cache.end()) return found->second;
    if (cache.size() > 200) {
        for (auto& t : cache) SDL_DestroyTexture(t.second.texture);
        cache.clear();
    }
    Text t{nullptr, 0, 0};
    if (SDL_Surface* surface = TTF_RenderUTF8_Blended(fontFor(s, font), s.c_str(), color)) {
        t = {SDL_CreateTextureFromSurface(r, surface), surface->w, surface->h};
        SDL_FreeSurface(surface);
    }
    cache[key] = t;
    return t;
}

void Ui::text(const std::string& s, int x, int y, int font, SDL_Color color, int maxWidth, int align) {
    if (s.empty()) return;
    std::string shown = s;
    int w = 0, h = 0;
    TTF_Font* face = fontFor(s, font);
    TTF_SizeUTF8(face, shown.c_str(), &w, &h);
    if (w > maxWidth) {
#ifdef NUBE_TEST
        fprintf(stderr, "CORTADO (%d > %d): %s\n", w, maxWidth, s.c_str());
#endif
        std::string cut = s;
        while (!cut.empty() && w > maxWidth) {
            // quita un caracter UTF-8 completo
            while (!cut.empty() && ((unsigned char)cut.back() & 0xC0) == 0x80) cut.pop_back();
            if (!cut.empty()) cut.pop_back();
            shown = cut + "...";
            TTF_SizeUTF8(face, shown.c_str(), &w, &h);
        }
    }
    Text t = render(shown, font, color);
    if (!t.texture) return;
    SDL_Rect to{align == 1 ? x - t.w / 2 : align == 2 ? x - t.w : x, y, t.w, t.h};
    SDL_RenderCopy(r, t.texture, nullptr, &to);
}

void Ui::draw(const View& v) {
    fill({0, 0, W, H}, BG);
    fill({0, 0, W, 88}, PANEL);
    text("Nube Partidas", 44, 20, 2, WHITE);
    fill(LANG, BG);
    text(std::string("+  ") + languageName(language()), LANG.x + LANG.w / 2, LANG.y + 8, 1, GREY, LANG.w - 10, 1);
    for (int i = 0; i < 2; ++i) {
        SDL_Rect tab = i ? TAB_DRIVE : TAB_SD;
        fill(tab, v.tab == i ? SELECT : BG);
        text(tr(i ? "En Drive" : "En la SD"), tab.x + tab.w / 2, tab.y + 8, 1, v.tab == i ? DARK : GREY, tab.w, 1);
    }

    int count = v.games.size();
    if (!count) {
        text(v.empty, W / 2, 330, 1, GREY, W - 100, 1);
    } else if (!v.open) {
        int first = v.game / PER_PAGE * PER_PAGE;
        for (int i = first; i < count && i < first + PER_PAGE; ++i) {
            SDL_Rect c = cardRect(i - first);
            if (i == v.game) fill({c.x - 5, c.y - 5, c.w + 10, c.h + 10}, SELECT);
            fill(c, PANEL);
            SDL_Rect art{c.x + 8, c.y + 8, c.w - 16, 156};
            fill(art, tileColor(v.games[i].title));
            if (!drawIcon(v.games[i].id, art))
                text(initials(v.games[i].title), c.x + c.w / 2, c.y + 40, 3, WHITE, c.w - 24, 1);
            text(v.games[i].title, c.x + 12, c.y + 174, 1, WHITE, c.w - 24);
            text(plural(v.games[i].copies.size()), c.x + 12, c.y + 214, 0, GREY);
        }
        if (count > PER_PAGE)
            text(tr("Página {n} de {total}", first / PER_PAGE + 1, (count + PER_PAGE - 1) / PER_PAGE),
                 W / 2, 654, 0, GREY, 300, 1);
    } else {
        const Game& g = v.games[v.game];
        fill({44, 104, 268, 268}, tileColor(g.title));
        if (!drawIcon(g.id, {44, 104, 268, 268})) text(initials(g.title), 178, 190, 3, WHITE, 250, 1);
        text(plural(g.copies.size()), 178, 388, 0, GREY, 260, 1);
        text(g.title, 344, 106, 2, WHITE, 890);
        int rows = g.copies.size(), first = v.row / ROWS * ROWS;
        for (int i = first; i < rows && i < first + ROWS; ++i) {
            SDL_Rect a = rowRect(i - first);
            fill(a, i == v.row ? SELECT : PANEL);
            text(g.copies[i].detail, a.x + 20, a.y + 14, 1, i == v.row ? DARK : WHITE, a.w - 40);
        }
        fill(BACK, PANEL);
        text(tr("B  Volver"), BACK.x + BACK.w / 2, BACK.y + 14, 1, WHITE, BACK.w, 1);
        fill(ACTION, SELECT);
        text(tr(v.tab ? "A  Descargar" : "A  Subir a Drive"), ACTION.x + ACTION.w / 2, ACTION.y + 14, 1, DARK, ACTION.w, 1);
    }
    if (!v.open && v.tab == 0 && count) {
        fill(ALL, SELECT);
        text(tr("Y  Subir todo"), ALL.x + ALL.w / 2, ALL.y + 8, 1, DARK, ALL.w, 1);
    }
    if (!v.open)
        text(tr("A Abrir    L/R Lista    X Actualizar    - Olvidar cuenta    + Idioma"), 44, 686, 0, GREY, W - 88);

    const Overlay& o = v.overlay;
    if (!o.show) return;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    fill({0, 0, W, H}, {0, 0, 0, 190});
    fill({190, 130, 900, 460}, PANEL);
    fill({190, 130, 900, 8}, SELECT);
    text(o.title, W / 2, 164, 2, WHITE, 860, 1);
    int y = 240;
    for (const auto& line : o.lines) { text(line, W / 2, y, 1, WHITE, 860, 1); y += 44; }
    text(o.big, W / 2, y + 6, 3, SELECT, 860, 1);
    if (o.percent >= 0) {
        fill({270, 440, 740, 28}, BG);
        fill({270, 440, 740 * (o.percent > 100 ? 100 : o.percent) / 100, 28}, SELECT);
        text(std::to_string(o.percent) + "%", W / 2, 480, 0, GREY, 200, 1);
    }
    for (int i = 0; i < (int)o.menu.size(); ++i) {
        SDL_Rect a = optionRect(i);
        fill(a, i == o.selected ? SELECT : BG);
        text(o.menu[i], a.x + a.w / 2, a.y + 10, 1, i == o.selected ? DARK : WHITE, a.w - 10, 1);
    }
    text(o.footer, W / 2, 540, 0, GREY, 860, 1);
}

Hit Ui::hit(const View& v, int x, int y, int& index) const {
    if (v.overlay.show) {
        for (int i = 0; i < (int)v.overlay.menu.size(); ++i)
            if (inside(optionRect(i), x, y)) { index = i; return Hit::Option; }
        return Hit::Back;
    }
    if (inside(LANG, x, y)) return Hit::Language;
    if (inside(TAB_SD, x, y)) return Hit::TabSd;
    if (inside(TAB_DRIVE, x, y)) return Hit::TabDrive;
    int count = v.games.size();
    if (!count) return Hit::None;
    if (!v.open) {
        if (v.tab == 0 && inside(ALL, x, y)) return Hit::UploadAll;
        int first = v.game / PER_PAGE * PER_PAGE;
        for (int i = first; i < count && i < first + PER_PAGE; ++i)
            if (inside(cardRect(i - first), x, y)) { index = i; return Hit::Card; }
    } else {
        int rows = v.games[v.game].copies.size(), first = v.row / ROWS * ROWS;
        for (int i = first; i < rows && i < first + ROWS; ++i)
            if (inside(rowRect(i - first), x, y)) { index = i; return Hit::Row; }
        if (inside(ACTION, x, y)) return Hit::Action;
        if (inside(BACK, x, y)) return Hit::Back;
    }
    return Hit::None;
}
