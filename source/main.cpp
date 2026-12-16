#include <cstdio>
#include <ctime>
#include <string>
#include <vector>
#include <curl/curl.h>
#include <coreinit/thread.h>
#include <coreinit/time.h>
#include <vpad/input.h>
#include <whb/log.h>
#include <whb/log_console.h>
#include <whb/proc.h>
#include "backups.h"
#include "drive.h"

#define APP_DIR "fs:/vol/external01/wiiu/apps/nube-partidas/"
#define BACKUPS "fs:/vol/external01/wiiu/backups"
#define TOKEN_FILE APP_DIR "sesion.txt"
#define ZIP_FILE APP_DIR "subida.zip"

static bool running = true;
static bool alive() {
    if (running) running = WHBProcIsRunning();
    return running;
}

static uint32_t buttons() {
    VPADStatus pad{};
    VPADReadError err;
    VPADRead(VPAD_CHAN_0, &pad, 1, &err);
    return err == VPAD_READ_SUCCESS ? pad.trigger : 0;
}

static void say(const std::string& s) {
    WHBLogPrintf("%s", s.c_str());
    WHBLogConsoleDraw();
}

static std::string readLine(FILE* f) {
    char buf[256] = {0};
    if (!fgets(buf, sizeof buf, f)) return "";
    std::string s = buf;
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    return s;
}

// Espera sin bloquear el menu HOME. Devuelve false si se cancela con B.
static bool wait(int seconds) {
    for (int i = 0; i < seconds * 10; ++i) {
        if (!alive() || (buttons() & VPAD_BUTTON_B)) return false;
        WHBLogConsoleDraw();
        OSSleepTicks(OSMillisecondsToTicks(100));
    }
    return true;
}

static bool loadConfig(Config& cfg) {
    cfg.ca_path = APP_DIR "cacert.pem";
    FILE* f = fopen(APP_DIR "credenciales.txt", "r");
    if (!f) { say("Falta credenciales.txt en la SD."); return false; }
    cfg.client_id = readLine(f);
    cfg.client_secret = readLine(f);
    fclose(f);
    if (cfg.client_id.empty() || cfg.client_secret.empty()) {
        say("credenciales.txt necesita dos lineas."); return false;
    }
    return true;
}

// Usa la sesion guardada; si no hay o caduco, vincula con un codigo
static bool signIn(const Config& cfg, std::string& access) {
    std::string error, refresh;
    if (FILE* f = fopen(TOKEN_FILE, "r")) {
        refresh = readLine(f);
        fclose(f);
    }
    if (!refresh.empty()) {
        say("Entrando en tu cuenta...");
        Refresh r = refreshToken(cfg, refresh, access, error);
        if (r == Refresh::Ok) return true;
        if (r == Refresh::Failed) { say("Error: " + error); return false; }
        remove(TOKEN_FILE);
        say("La sesion caduco. Vincula de nuevo.");
    }
    DeviceCode code;
    say("Conectando con Google...");
    if (!requestCode(cfg, code, error)) { say("Error: " + error); return false; }
    say("En tu telefono abre: " + code.url);
    say("Escribe el codigo:   " + code.user_code);
    say("Esperando autorizacion (B para cancelar)");
    int interval = code.interval;
    const OSTime end = OSGetTime() + OSSecondsToTicks(code.expires);
    while (true) {
        if (!wait(interval)) { say("Cancelado."); return false; }
        if (OSGetTime() > end) { say("El codigo caduco."); return false; }
        Poll p = pollToken(cfg, code, access, refresh, error);
        if (p == Poll::Ok) break;
        if (p == Poll::SlowDown) interval += 5;
        if (p == Poll::Failed) { say("Error: " + error); return false; }
    }
    if (!refresh.empty()) {
        if (FILE* f = fopen(TOKEN_FILE, "w")) {
            fprintf(f, "%s\n", refresh.c_str());
            fclose(f);
        }
    }
    return true;
}

static void upload(const Config& cfg, const Backup& b) {
    std::string access, folder, error;
    say("");
    say(b.label);
    if (!signIn(cfg, access)) return;
    say("Comprimiendo... (B para cancelar)");
    auto keepGoing = [] { return alive() && !(buttons() & VPAD_BUTTON_B); };
    if (!zipFolder(b.path, ZIP_FILE, keepGoing, error)) { say("Error: " + error); return; }

    char date[32];
    time_t now = time(nullptr);
    strftime(date, sizeof date, "%Y%m%d-%H%M%S", localtime(&now));
    std::string name = b.name + " - " + date + ".zip";

    say("Subiendo... (B para cancelar)");
    int shown = 0;
    Progress progress = [&](int percent) {
        if (percent >= shown + 10) {
            shown = percent - percent % 10;
            say(std::to_string(shown) + "%");
        }
        return keepGoing();
    };
    if (ensureFolder(cfg, access, "Nube Partidas", folder, error) &&
        uploadFile(cfg, access, folder, name, ZIP_FILE, progress, error))
        say("Listo. Guardado en la carpeta Nube Partidas.");
    else
        say("Error: " + error);
    remove(ZIP_FILE);
}

// La consola muestra 16 lineas: cada dibujo las rellena todas
static void draw(const std::vector<Backup>& list, int selected) {
    const int rows = 12;
    int first = selected / rows * rows;
    WHBLogPrintf("Nube Partidas 0.2 - copia %d de %d", selected + 1, (int)list.size());
    WHBLogPrintf("");
    for (int i = first; i < first + rows; ++i)
        WHBLogPrintf("%s %s", i == selected ? ">" : " ", i < (int)list.size() ? list[i].label.c_str() : "");
    WHBLogPrintf("");
    WHBLogPrintf("A: subir  Arriba/Abajo: elegir  Izq/Der: pagina  Y: olvidar cuenta");
    WHBLogConsoleDraw();
}

static void run() {
    Config cfg;
    if (!loadConfig(cfg)) return;
    std::vector<Backup> list = listBackups(BACKUPS);
    if (list.empty()) { say("No hay copias de SaveMii en sd:/wiiu/backups."); return; }

    int selected = 0, count = list.size();
    draw(list, selected);
    while (alive()) {
        uint32_t b = buttons();
        int before = selected;
        if (b & VPAD_BUTTON_UP) selected = (selected + count - 1) % count;
        if (b & VPAD_BUTTON_DOWN) selected = (selected + 1) % count;
        if (b & VPAD_BUTTON_LEFT) selected = selected >= 12 ? selected - 12 : 0;
        if (b & VPAD_BUTTON_RIGHT) selected = selected + 12 < count ? selected + 12 : count - 1;
        if (b & VPAD_BUTTON_A) {
            upload(cfg, list[selected]);
            say("Pulsa B para volver a la lista.");
            while (alive() && !(buttons() & VPAD_BUTTON_B)) {
                WHBLogConsoleDraw();
                OSSleepTicks(OSMillisecondsToTicks(100));
            }
            if (alive()) draw(list, selected);
        } else if (b & VPAD_BUTTON_Y) {
            remove(TOKEN_FILE);
            say("Cuenta olvidada en esta consola.");
        } else if (selected != before) {
            draw(list, selected);
        } else {
            WHBLogConsoleDraw();
        }
        OSSleepTicks(OSMillisecondsToTicks(50));
    }
}

int main() {
    WHBProcInit();
    WHBLogConsoleInit();
    curl_global_init(CURL_GLOBAL_DEFAULT);
    run();
    if (alive()) say("Pulsa HOME para salir.");
    while (alive()) {
        WHBLogConsoleDraw();
        OSSleepTicks(OSMillisecondsToTicks(100));
    }
    curl_global_cleanup();
    WHBLogConsoleFree();
    WHBProcShutdown();
    return 0;
}
