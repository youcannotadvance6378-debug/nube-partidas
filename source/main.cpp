#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>
#include <curl/curl.h>
#include <SDL.h>
#include <SDL_ttf.h>
#ifdef __WIIU__
#include <coreinit/memory.h>
#endif
#include "backups.h"
#include "catalog.h"
#include "drive.h"
#include "ui.h"

#ifdef __WIIU__
#define APP_DIR "fs:/vol/external01/wiiu/apps/nube-partidas/"
#define BACKUPS "fs:/vol/external01/wiiu/backups"
#endif
#define TOKEN_FILE APP_DIR "sesion.txt"
#define ZIP_FILE APP_DIR "subida.zip"
#define DOWN_FILE APP_DIR "descarga.zip"
#define TEMP_DIR APP_DIR "restaurando"

#ifdef NUBE_TEST
void testFrame(SDL_Renderer*, const View&);
#endif

namespace {
SDL_Renderer* renderer;
Ui ui;
View view;
std::vector<Backup> local;
std::vector<RemoteFile> remote;
bool running = true, visible = true, cancel = false, busy = false;
Uint32 lastFrame = 0;

void frame() {
    if (!visible) { SDL_Delay(16); return; }
    ui.draw(view);
#ifdef NUBE_TEST
    testFrame(renderer, view);
#endif
    SDL_RenderPresent(renderer);
    lastFrame = SDL_GetTicks();
}

// Eventos comunes a la pantalla principal y a las tareas largas
void systemEvent(const SDL_Event& e) {
    if (e.type == SDL_QUIT) { running = false; cancel = true; }
    if (e.type == SDL_APP_DIDENTERBACKGROUND) visible = false;
    if (e.type == SDL_APP_DIDENTERFOREGROUND) visible = true;
    if (e.type == SDL_CONTROLLERDEVICEADDED) SDL_GameControllerOpen(e.cdevice.which);
}

// Se llama durante las tareas largas. Devuelve false si hay que cancelar.
bool tick() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        systemEvent(e);
        if (e.type == SDL_CONTROLLERBUTTONDOWN && e.cbutton.button == SDL_CONTROLLER_BUTTON_B) cancel = true;
        // tocar el cuadro tambien cancela, solo mientras hay una tarea
        if (e.type == SDL_MOUSEBUTTONDOWN && busy) cancel = true;
    }
    if (SDL_GetTicks() - lastFrame >= 50) frame();
    return running && !cancel;
}

void status(const std::string& title, const std::string& line = "", int percent = -1) {
    view.overlay = Overlay();
    view.overlay.show = true;
    view.overlay.title = title;
    if (!line.empty()) view.overlay.lines.push_back(line);
    view.overlay.percent = percent;
    view.overlay.footer = "B  Cancelar";
    frame();
}

// Muestra un resultado y espera a que se cierre
void message(const std::string& title, const std::vector<std::string>& lines) {
    view.overlay = Overlay();
    view.overlay.show = true;
    view.overlay.title = title;
    view.overlay.lines = lines;
    view.overlay.footer = "A / B  Continuar";
    busy = false;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            systemEvent(e);
            if (e.type == SDL_MOUSEBUTTONDOWN ||
                (e.type == SDL_CONTROLLERBUTTONDOWN && (e.cbutton.button == SDL_CONTROLLER_BUTTON_A ||
                                                        e.cbutton.button == SDL_CONTROLLER_BUTTON_B))) {
                view.overlay.show = false;
                return;
            }
        }
        frame();
    }
}

// Los errores largos se reparten en varias lineas
void failure(const std::string& error) {
    if (error == "cancelado" || cancel) { message("Cancelado", {}); return; }
    std::vector<std::string> lines;
    for (size_t p = 0; p < error.size() && lines.size() < 5;) {
        size_t end = p + 55 < error.size() ? p + 55 : error.size();
        while (end < error.size() && ((unsigned char)error[end] & 0xC0) == 0x80) ++end;
        lines.push_back(error.substr(p, end - p));
        p = end;
    }
    message("No se pudo completar", lines);
}

std::string readLine(FILE* f) {
    char buf[256] = {0};
    if (!fgets(buf, sizeof buf, f)) return "";
    std::string s = buf;
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    return s;
}

bool loadConfig(Config& cfg) {
    cfg.ca_path = APP_DIR "cacert.pem";
#ifdef NUBE_TEST
    cfg.ca_path = "";
    cfg.auth_base = cfg.api_base = getenv("NUBE_API");
#endif
    FILE* f = fopen(APP_DIR "credenciales.txt", "r");
    if (!f) return false;
    cfg.client_id = readLine(f);
    cfg.client_secret = readLine(f);
    fclose(f);
    return !cfg.client_id.empty() && !cfg.client_secret.empty();
}

// Usa la sesion guardada; si no hay o caduco, vincula con un codigo
bool signIn(Config& cfg, std::string& access) {
    if (!loadConfig(cfg)) {
        message("Falta la credencial", {"Revisa credenciales.txt en la SD:", "ID en la línea 1 y secreto en la 2."});
        return false;
    }
    std::string error, refresh;
    if (FILE* f = fopen(TOKEN_FILE, "r")) {
        refresh = readLine(f);
        fclose(f);
    }
    if (!refresh.empty()) {
        status("Entrando en tu cuenta...");
        Refresh r = refreshToken(cfg, refresh, access, error);
        if (r == Refresh::Ok) return true;
        if (r == Refresh::Failed) { failure(error); return false; }
        remove(TOKEN_FILE);
    }
    DeviceCode code;
    status("Conectando con Google...");
    if (!requestCode(cfg, code, error)) { failure(error); return false; }
    status("Vincula tu cuenta", "En tu teléfono abre:");
    view.overlay.lines.push_back(code.url);
    view.overlay.lines.push_back("y escribe este código:");
    view.overlay.big = code.user_code;
    int interval = code.interval;
    const Uint32 start = SDL_GetTicks();
    while (true) {
        const Uint32 next = SDL_GetTicks() + interval * 1000;
        while (SDL_GetTicks() < next)
            if (!tick()) { message("Cancelado", {}); return false; }
        if (SDL_GetTicks() - start > (Uint32)code.expires * 1000) { failure("El código caducó."); return false; }
        Poll p = pollToken(cfg, code, access, refresh, error);
        if (p == Poll::Ok) break;
        if (p == Poll::SlowDown) interval += 5;
        if (p == Poll::Failed) { failure(error); return false; }
    }
    if (!refresh.empty()) {
        if (FILE* f = fopen(TOKEN_FILE, "w")) {
            fprintf(f, "%s\n", refresh.c_str());
            fclose(f);
        }
    }
    return true;
}

void showLocal() {
    view.tab = 0;
    view.game = view.row = 0;
    view.open = false;
    local = listBackups(BACKUPS);
    std::vector<Copy> copies;
    for (size_t i = 0; i < local.size(); ++i) copies.push_back({local[i].game, local[i].detail, (int)i});
    view.games = groupByGame(copies);
    view.empty = "No hay copias de SaveMii en la SD.";
}

void showDrive() {
    view.tab = 1;
    view.game = view.row = 0;
    view.open = false;
    view.games.clear();
    view.empty = "Pulsa X para buscar tus copias en Drive.";
    remote.clear();
    Config cfg;
    std::string access, folder, error;
    cancel = false;
    busy = true;
    if (!signIn(cfg, access)) { busy = false; return; }
    status("Buscando copias en Drive...");
    bool ok = ensureFolder(cfg, access, "Nube Partidas", folder, error) &&
              listFiles(cfg, access, folder, remote, error);
    busy = false;
    view.overlay.show = false;
    if (!ok) { failure(error); return; }
    std::vector<Copy> copies;
    for (size_t i = 0; i < remote.size(); ++i) copies.push_back(parseRemote(remote[i].name, i));
    view.games = groupByGame(copies);
    view.empty = "Todavía no hay copias en la carpeta Nube Partidas.";
}

void transfer() {
    const Copy copy = view.games[view.game].copies[view.row];
    const bool down = view.tab == 1;
    Config cfg;
    std::string access, error;
    cancel = false;
    busy = true;
    if (!signIn(cfg, access)) { busy = false; return; }
    Progress progress = [](int percent) {
        view.overlay.percent = percent;
        return tick();
    };
    auto keepGoing = [] { return tick(); };

    if (down) {
        std::string slot;
        status("Descargando...", copy.game, 0);
        if (downloadFile(cfg, access, remote[copy.source].id, DOWN_FILE, progress, error) &&
            restoreToFreeSlot(DOWN_FILE, BACKUPS, TEMP_DIR, keepGoing, slot, error)) {
            message("Descarga completa", {"Guardado en sd:/wiiu/backups/", slot.substr(std::string(BACKUPS).size() + 1),
                                           "Restáuralo con SaveMii desde esa ranura."});
        } else {
            failure(error);
        }
        remove(DOWN_FILE);
    } else {
        const Backup b = local[copy.source];
        std::string folder;
        status("Comprimiendo...", copy.game);
        bool ok = zipFolder(b.path, ZIP_FILE, keepGoing, error);
        if (ok) {
            char date[32];
            time_t now = time(nullptr);
            strftime(date, sizeof date, "%Y%m%d-%H%M%S", localtime(&now));
            status("Subiendo...", copy.game, 0);
            ok = ensureFolder(cfg, access, "Nube Partidas", folder, error) &&
                 uploadFile(cfg, access, folder, b.name + " - " + date + ".zip", ZIP_FILE, progress, error);
        }
        if (ok) message("Copia guardada", {copy.game, "Está en la carpeta Nube Partidas de tu Drive."});
        else failure(error);
        remove(ZIP_FILE);
    }
    busy = false;
}

void activate() {
    if (view.games.empty()) return;
    if (!view.open) { view.open = true; view.row = 0; }
    else transfer();
}

void move(int dx, int dy) {
    int count = view.games.size();
    if (!count) return;
    if (view.open) {
        int rows = view.games[view.game].copies.size();
        view.row = (view.row + dy + rows) % rows;
    } else {
        int next = view.game + dx + dy * Ui::COLUMNS;
        if (next >= 0 && next < count) view.game = next;
    }
}

void handle(const SDL_Event& e) {
    systemEvent(e);
    if (e.type == SDL_CONTROLLERBUTTONDOWN) {
        switch (e.cbutton.button) {
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: move(-1, 0); break;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: move(1, 0); break;
        case SDL_CONTROLLER_BUTTON_DPAD_UP: move(0, -1); break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: move(0, 1); break;
        case SDL_CONTROLLER_BUTTON_A: activate(); break;
        case SDL_CONTROLLER_BUTTON_B: view.open = false; break;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: showLocal(); break;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: if (view.tab != 1) showDrive(); break;
        case SDL_CONTROLLER_BUTTON_X: if (view.tab) showDrive(); else showLocal(); break;
        case SDL_CONTROLLER_BUTTON_BACK:
            remove(TOKEN_FILE);
            showLocal();
            message("Cuenta olvidada", {"La próxima vez se pedirá un código."});
            break;
        }
    } else if (e.type == SDL_MOUSEBUTTONDOWN) {
        int index = 0;
        switch (ui.hit(view, e.button.x, e.button.y, index)) {
        case Hit::TabSd: showLocal(); break;
        case Hit::TabDrive: showDrive(); break;
        case Hit::Card: view.game = index; activate(); break;
        case Hit::Row: view.row = index; break;
        case Hit::Action: transfer(); break;
        case Hit::Back: view.open = false; break;
        case Hit::None: break;
        }
    }
}
}

int main(int, char**) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0 || TTF_Init() != 0) return 1;
    SDL_Window* window = SDL_CreateWindow("Nube Partidas", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                                          Ui::W, Ui::H, 0);
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) renderer = SDL_CreateRenderer(window, -1, 0);
    SDL_RenderSetLogicalSize(renderer, Ui::W, Ui::H);

    // En la Wii U se usa la fuente del sistema
    void* font = nullptr;
    uint32_t fontSize = 0;
#ifdef __WIIU__
    OSGetSharedData(OS_SHAREDDATATYPE_FONT_STANDARD, 0, &font, &fontSize);
#else
    size_t loaded = 0;
    font = SDL_LoadFile(getenv("NUBE_FONT"), &loaded);
    fontSize = loaded;
#endif
    if (renderer && font && ui.init(renderer, font, fontSize)) {
        curl_global_init(CURL_GLOBAL_DEFAULT);
        showLocal();
        while (running) {
            SDL_Event e;
            while (running && SDL_PollEvent(&e)) handle(e);
            if (running) frame();
        }
        curl_global_cleanup();
    }
    ui.quit();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
    return 0;
}
