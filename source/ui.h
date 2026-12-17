#pragma once
#include <SDL.h>
#include <SDL_ttf.h>
#include <map>
#include <string>
#include <vector>
#include "catalog.h"

struct Overlay {
    bool show = false;
    std::string title, big, footer;
    std::vector<std::string> lines;
    int percent = -1;
};

struct View {
    int tab = 0;                 // 0: SD, 1: Drive
    std::vector<Game> games;
    int game = 0, row = 0;
    bool open = false;           // ficha del juego abierta
    std::string empty;           // mensaje cuando no hay juegos
    Overlay overlay;
};

enum class Hit { None, TabSd, TabDrive, Card, Row, Action, Back, UploadAll };

class Ui {
public:
    static const int W = 1280, H = 720, COLUMNS = 4, PER_PAGE = 8, ROWS = 6;
    // La fuente se lee de memoria, que debe seguir viva mientras exista Ui
    bool init(SDL_Renderer* renderer, const void* font, int size);
    void quit();
    bool hasIcon(const std::string& id) const { return icons.count(id) > 0; }
    // rgba nulo: el juego no tiene icono (se recuerda para no buscarlo otra vez)
    void setIcon(const std::string& id, const void* rgba, int w, int h);
    void draw(const View& view);
    Hit hit(const View& view, int x, int y, int& index) const;

private:
    struct Text { SDL_Texture* texture; int w, h; };
    SDL_Renderer* r = nullptr;
    TTF_Font* fonts[4] = {};
    std::map<std::string, Text> cache;
    std::map<std::string, SDL_Texture*> icons;

    bool drawIcon(const std::string& id, SDL_Rect area);

    void fill(SDL_Rect rect, SDL_Color color);
    Text render(const std::string& s, int font, SDL_Color color);
    // align: 0 izquierda, 1 centro, 2 derecha
    void text(const std::string& s, int x, int y, int font, SDL_Color color, int maxWidth = W, int align = 0);
};
