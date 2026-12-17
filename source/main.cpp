#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <curl/curl.h>
#include <SDL.h>
#include <SDL_ttf.h>
#ifdef __WIIU__
#include <coreinit/memory.h>
#include <coreinit/userconfig.h>
#include <mocha/mocha.h>
#endif
#include "backups.h"
#include "catalog.h"
#include "drive.h"
#include "i18n.h"
#include "tga.h"
#include "ui.h"

#ifdef __WIIU__
#define APP_DIR "fs:/vol/external01/wiiu/apps/nube-partidas/"
#define BACKUPS "fs:/vol/external01/wiiu/backups"
// Solo para leer los iconos de los juegos instalados
#define MLC_TITLES "nube_mlc:/usr/title/"
#define USB_TITLES "nube_usb:/usr/title/"
#endif
#define TOKEN_FILE APP_DIR "sesion.txt"
#define LANG_FILE APP_DIR "idioma.txt"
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

// Idioma elegido en la app o, si no hay, el de la consola
int startLanguage() {
    if (FILE* f = fopen(LANG_FILE, "r")) {
        int saved = -1;
        int read = fscanf(f, "%d", &saved);
        fclose(f);
        if (read == 1 && saved >= 0 && saved < LANGUAGES) return saved;
    }
#ifdef __WIIU__
    // Orden de los idiomas en la Wii U
    static const int CONSOLE[] = {JA, EN, FR, DE, IT, ES, ZH, KO, NL, PT, RU, ZHT};
    UCHandle handle = UCOpen();
    if (handle >= 0) {
        alignas(0x40) static uint32_t value;
        alignas(0x40) static UCSysConfig config;
        snprintf(config.name, sizeof config.name, "cafe.language");
        config.dataType = UC_DATATYPE_UNSIGNED_INT;
        config.dataSize = sizeof value;
        config.data = &value;
        UCError result = UCReadSysConfig(handle, 1, &config);
        UCClose(handle);
        if (result == UC_ERROR_OK && value < 12) return CONSOLE[value];
    }
#endif
    return EN;
}

// Que fuente del sistema va primero para cada idioma
void applyLanguage(int value) {
    setLanguage(value);
    ui.prefer(value == ZH ? 1 : value == KO ? 2 : value == ZHT ? 3 : 0);
}

std::string iconData(const std::string& id) {
    for (const char* base : {MLC_TITLES, USB_TITLES}) {
        std::string path = std::string(base) + id.substr(0, 8) + "/" + id.substr(8) + "/meta/iconTex.tga";
        if (FILE* f = fopen(path.c_str(), "rb")) {
            std::string data(1 << 20, '\0');
            data.resize(fread(&data[0], 1, data.size(), f));
            fclose(f);
            return data;
        }
    }
    return "";
}

void loadIcons() {
    for (const auto& g : view.games) {
        if (g.id.size() != 16 || g.id.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos ||
            ui.hasIcon(g.id)) continue;
        std::vector<uint8_t> rgba;
        int w = 0, h = 0;
        bool ok = decodeTga(iconData(g.id), rgba, w, h);
        ui.setIcon(g.id, ok ? rgba.data() : nullptr, w, h);
    }
}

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
    view.overlay.title = tr(title);
    if (!line.empty()) view.overlay.lines.push_back(tr(line));
    view.overlay.percent = percent;
    view.overlay.footer = tr("B  Cancelar");
    frame();
}

// Muestra un resultado y espera a que se cierre
void message(const std::string& title, const std::vector<std::string>& lines) {
    view.overlay = Overlay();
    view.overlay.show = true;
    view.overlay.title = tr(title);
    for (const auto& line : lines) view.overlay.lines.push_back(tr(line));
    view.overlay.footer = tr("A / B  Continuar");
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
    const std::string shown = tr(error);
    std::vector<std::string> lines;
    for (size_t p = 0; p < shown.size() && lines.size() < 5;) {
        size_t end = p + 55 < shown.size() ? p + 55 : shown.size();
        while (end < shown.size() && ((unsigned char)shown[end] & 0xC0) == 0x80) ++end;
        lines.push_back(shown.substr(p, end - p));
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
    view.overlay.lines.push_back(tr("y escribe este código:"));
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
    for (size_t i = 0; i < local.size(); ++i) copies.push_back({local[i].game, localDetail(local[i].detail), (int)i, local[i].id});
    view.games = groupByGame(copies);
    loadIcons();
    view.empty = tr("No hay copias de SaveMii en la SD.");
}

void showDrive() {
    view.tab = 1;
    view.game = view.row = 0;
    view.open = false;
    view.games.clear();
    view.empty = tr("Pulsa X para buscar tus copias en Drive.");
    remote.clear();
    Config cfg;
    std::string access, error;
    cancel = false;
    busy = true;
    if (!signIn(cfg, access)) { busy = false; return; }
    status("Buscando copias en Drive...");
    bool ok = listFiles(cfg, access, remote, error);
    busy = false;
    view.overlay.show = false;
    if (!ok) { failure(error); return; }
    std::vector<Copy> copies;
    // Las copias antiguas no llevan el id del juego: se toma de la SD por el nombre
    const std::vector<Backup> onSd = listBackups(BACKUPS);
    for (size_t i = 0; i < remote.size(); ++i) {
        Copy c = parseRemote(remote[i].name, i);
        c.id = remote[i].titleId;
        c.detail = localDetail(c.detail);
        for (const auto& b : onSd)
            if (c.id.empty() && b.game == c.game) c.id = b.id;
        copies.push_back(c);
    }
    view.games = groupByGame(copies);
    loadIcons();
    view.empty = tr("Todavía no hay copias en la carpeta Nube Partidas.");
}

// Comprime y sube una copia a la carpeta de su juego. skipped: ya estaba en Drive.
bool uploadBackup(const Config& cfg, const std::string& access, const Backup& b,
                  std::map<std::string, std::string>& folders, const std::set<std::string>* existing,
                  const std::string& heading, bool& skipped, std::string& error) {
    Progress progress = [](int percent) {
        view.overlay.percent = percent;
        return tick();
    };
    auto keepGoing = [] { return tick(); };
    skipped = false;
    Tags tags{b.id, ""};
    status(heading.empty() ? "Comprimiendo..." : heading, b.game);
    if (!zipFolder(b.path, ZIP_FILE, keepGoing, error, &tags.fingerprint)) return false;
    bool ok = true;
    if (existing && existing->count(tags.titleId + tags.fingerprint)) {
        skipped = true;
    } else {
        std::string& root = folders[""];
        if (root.empty()) ok = ensureFolder(cfg, access, "Nube Partidas", "", root, error);
        std::string& folder = folders["/" + b.game];
        if (ok && folder.empty()) ok = ensureFolder(cfg, access, b.game, root, folder, error);
        if (ok) {
            char date[32];
            time_t now = time(nullptr);
            strftime(date, sizeof date, "%Y%m%d-%H%M%S", localtime(&now));
            status(heading.empty() ? "Subiendo..." : heading, b.game, 0);
            ok = uploadFile(cfg, access, folder, b.name + " - " + date + ".zip", ZIP_FILE, tags, progress, error);
        }
    }
    remove(ZIP_FILE);
    return ok;
}

// Pregunta antes de una tarea larga: A acepta, B o tocar cancela
bool confirm(const std::string& title, const std::vector<std::string>& lines) {
    view.overlay = Overlay();
    view.overlay.show = true;
    view.overlay.title = tr(title);
    for (const auto& line : lines) view.overlay.lines.push_back(tr(line));
    view.overlay.footer = tr("A  Empezar      B  Cancelar");
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            systemEvent(e);
            bool button = e.type == SDL_CONTROLLERBUTTONDOWN;
            if (button && e.cbutton.button == SDL_CONTROLLER_BUTTON_A) { view.overlay.show = false; return true; }
            if (e.type == SDL_MOUSEBUTTONDOWN || (button && e.cbutton.button == SDL_CONTROLLER_BUTTON_B)) {
                view.overlay.show = false;
                return false;
            }
        }
        frame();
    }
    return false;
}

void uploadAll() {
    if (view.tab != 0 || view.open || local.empty()) return;
    const int total = local.size();
    if (!confirm("Subir todo", {tr(total == 1 ? "{n} copia en la SD." : "{n} copias en la SD.", total),
                                "Las que ya se subieron igual se omiten."})) return;
    Config cfg;
    std::string access, error, firstError;
    cancel = false;
    busy = true;
    if (!signIn(cfg, access)) { busy = false; return; }
    Uint32 signedAt = SDL_GetTicks();
    status("Revisando tu Drive...");
    std::vector<RemoteFile> files;
    if (!listFiles(cfg, access, files, error)) { failure(error); busy = false; return; }
    std::set<std::string> existing;
    for (const auto& f : files)
        if (!f.fingerprint.empty()) existing.insert(f.titleId + f.fingerprint);

    std::map<std::string, std::string> folders;
    int sent = 0, repeated = 0, failed = 0, streak = 0;
    for (int i = 0; i < total && running && !cancel && streak < 3; ++i) {
        // El permiso de Google dura una hora: se renueva antes
        if (SDL_GetTicks() - signedAt > 45 * 60 * 1000) {
            if (!signIn(cfg, access)) break;
            signedAt = SDL_GetTicks();
        }
        bool skipped = false;
        error.clear();
        const std::string heading = tr("Copia {n} de {total}", i + 1, total);
        if (uploadBackup(cfg, access, local[i], folders, &existing, heading, skipped, error)) {
            skipped ? ++repeated : ++sent;
            streak = 0;
        } else if (!cancel) {
            ++failed;
            ++streak;
            if (firstError.empty()) firstError = local[i].game + ": " + tr(error);
        }
    }
    std::vector<std::string> lines{tr("Subidas: {n}", sent), tr("Ya estaban: {n}", repeated),
                                   tr("Con error: {n}", failed)};
    if (!firstError.empty()) lines.push_back(firstError.substr(0, 60));
    int pending = total - sent - repeated - failed;
    if (pending) lines.push_back(tr("Sin procesar: {n}", pending));
    message(cancel ? "Cancelado" : "Terminado", lines);
    busy = false;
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
        std::map<std::string, std::string> folders;
        bool skipped = false;
        if (uploadBackup(cfg, access, local[copy.source], folders, nullptr, "", skipped, error))
            message("Copia guardada", {copy.game, "Está en Nube Partidas, en la carpeta del juego."});
        else
            failure(error);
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

// Vuelve a armar la pantalla con el idioma nuevo, sin consultar Drive otra vez
void refreshTexts() {
    const int tab = view.tab;
    if (tab == 0) { showLocal(); return; }
    for (auto& game : view.games)
        for (auto& copy : game.copies) {
            Copy c = parseRemote(remote[copy.source].name, copy.source);
            copy.detail = localDetail(c.detail);
        }
    view.empty = tr(remote.empty() ? "Pulsa X para buscar tus copias en Drive." : "");
}

void chooseLanguage() {
    view.overlay = Overlay();
    view.overlay.show = true;
    view.overlay.title = tr("Idioma");
    for (int i = 0; i < LANGUAGES; ++i) view.overlay.menu.push_back(languageName(i));
    view.overlay.selected = language();
    view.overlay.footer = tr("B  Cancelar");
    int chosen = -1;
    bool open = true;
    while (running && open) {
        SDL_Event e;
        while (open && SDL_PollEvent(&e)) {
            systemEvent(e);
            int& at = view.overlay.selected;
            if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                switch (e.cbutton.button) {
                case SDL_CONTROLLER_BUTTON_DPAD_LEFT: at = (at + LANGUAGES - 1) % LANGUAGES; break;
                case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: at = (at + 1) % LANGUAGES; break;
                case SDL_CONTROLLER_BUTTON_DPAD_UP: at = (at + LANGUAGES - 3) % LANGUAGES; break;
                case SDL_CONTROLLER_BUTTON_DPAD_DOWN: at = (at + 3) % LANGUAGES; break;
                case SDL_CONTROLLER_BUTTON_A: chosen = at; open = false; break;
                case SDL_CONTROLLER_BUTTON_B: open = false; break;
                }
            } else if (e.type == SDL_MOUSEBUTTONDOWN) {
                int index = 0;
                if (ui.hit(view, e.button.x, e.button.y, index) == Hit::Option) chosen = index;
                open = false;
            }
        }
        if (open) frame();
    }
    view.overlay = Overlay();
    if (chosen < 0) return;
    applyLanguage(chosen);
    if (FILE* f = fopen(LANG_FILE, "w")) {
        fprintf(f, "%d\n", chosen);
        fclose(f);
    }
    refreshTexts();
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
        case SDL_CONTROLLER_BUTTON_Y: uploadAll(); break;
        case SDL_CONTROLLER_BUTTON_START: chooseLanguage(); break;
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
        case Hit::UploadAll: uploadAll(); break;
        case Hit::Language: chooseLanguage(); break;
        case Hit::Option: break;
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

    // En la Wii U se usan las fuentes del sistema
    std::vector<Ui::Font> fonts;
#ifdef __WIIU__
    for (auto type : {OS_SHAREDDATATYPE_FONT_STANDARD, OS_SHAREDDATATYPE_FONT_CHINESE,
                      OS_SHAREDDATATYPE_FONT_KOREAN, OS_SHAREDDATATYPE_FONT_TAIWANESE}) {
        void* data = nullptr;
        uint32_t size = 0;
        if (OSGetSharedData(type, 0, &data, &size)) fonts.push_back({data, (int)size});
        else fonts.push_back({nullptr, 0});
    }
#else
    for (const char* variable : {"NUBE_FONT", "NUBE_FONT2"}) {
        size_t size = 0;
        const char* path = getenv(variable);
        void* data = path ? SDL_LoadFile(path, &size) : nullptr;
        fonts.push_back({data, (int)size});
    }
#endif
    if (renderer && ui.init(renderer, fonts)) {
        applyLanguage(startLanguage());
        curl_global_init(CURL_GLOBAL_DEFAULT);
#ifdef __WIIU__
        // Sin Mocha la app funciona igual, pero muestra iniciales en vez de iconos
        const bool mocha = Mocha_InitLibrary() == MOCHA_RESULT_SUCCESS;
        if (mocha) {
            Mocha_MountFS("nube_mlc", nullptr, "/vol/storage_mlc01");
            Mocha_MountFS("nube_usb", nullptr, "/vol/storage_usb01");
        }
#endif
        showLocal();
        while (running) {
            SDL_Event e;
            while (running && SDL_PollEvent(&e)) handle(e);
            if (running) frame();
        }
#ifdef __WIIU__
        if (mocha) {
            Mocha_UnmountFS("nube_mlc");
            Mocha_UnmountFS("nube_usb");
            Mocha_DeInitLibrary();
        }
#endif
        curl_global_cleanup();
    }
    ui.quit();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
    return 0;
}
