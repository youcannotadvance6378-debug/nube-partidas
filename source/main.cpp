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
#define DOWN_FILE APP_DIR "descarga.zip"
#define TEMP_DIR APP_DIR "restaurando"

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

static bool cancelled() { return !alive() || (buttons() & VPAD_BUTTON_B); }

static Progress showProgress(int& shown) {
    return [&shown](int percent) {
        if (percent >= shown + 10) {
            shown = percent - percent % 10;
            say(std::to_string(shown) + "%");
        }
        return !cancelled();
    };
}

static bool listDrive(const Config& cfg, std::vector<RemoteFile>& files) {
    std::string access, folder, error;
    say("");
    if (!signIn(cfg, access)) return false;
    say("Buscando copias en Drive...");
    files.clear();
    if (ensureFolder(cfg, access, "Nube Partidas", folder, error) &&
        listFiles(cfg, access, folder, files, error)) {
        if (!files.empty()) return true;
        say("No hay copias en la carpeta Nube Partidas.");
    } else {
        say("Error: " + error);
    }
    return false;
}

static void download(const Config& cfg, const RemoteFile& file) {
    std::string access, error, slot;
    say("");
    say(file.name);
    if (!signIn(cfg, access)) return;
    say("Descargando... (B para cancelar)");
    int shown = 0;
    Progress progress = showProgress(shown);
    auto keepGoing = [] { return !cancelled(); };
    if (downloadFile(cfg, access, file.id, DOWN_FILE, progress, error) &&
        restoreToFreeSlot(DOWN_FILE, BACKUPS, TEMP_DIR, keepGoing, slot, error)) {
        say("Listo. Guardado en:");
        say(slot.substr(std::string(BACKUPS).size() + 1));
        say("Restauralo con SaveMii desde esa ranura.");
    } else {
        say("Error: " + error);
    }
    remove(DOWN_FILE);
}

static void waitBack() {
    say("Pulsa B para volver a la lista.");
    while (alive() && !(buttons() & VPAD_BUTTON_B)) {
        WHBLogConsoleDraw();
        OSSleepTicks(OSMillisecondsToTicks(100));
    }
}

// La consola muestra 16 lineas: cada dibujo las rellena todas
static void draw(const std::vector<std::string>& labels, int selected, bool drive) {
    const int rows = 12;
    int count = labels.size();
    int first = selected / rows * rows;
    WHBLogPrintf("Nube Partidas 0.3 - %s (%d de %d)", drive ? "EN DRIVE" : "EN LA SD",
                 count ? selected + 1 : 0, count);
    WHBLogPrintf("");
    for (int i = first; i < first + rows; ++i)
        WHBLogPrintf("%s %s", i == selected && i < count ? ">" : " ", i < count ? labels[i].c_str() : "");
    WHBLogPrintf("");
    WHBLogPrintf("A: %s  X: ver %s  Izq/Der: pagina  Y: olvidar cuenta",
                 drive ? "descargar" : "subir", drive ? "la SD" : "Drive");
    WHBLogConsoleDraw();
}

static void run() {
    Config cfg;
    if (!loadConfig(cfg)) return;

    bool drive = false;
    std::vector<Backup> local;
    std::vector<RemoteFile> remote;
    std::vector<std::string> labels;
    int selected = 0;
    auto showLocal = [&] {
        drive = false;
        selected = 0;
        local = listBackups(BACKUPS);
        labels.clear();
        for (const auto& b : local) labels.push_back(b.label);
        draw(labels, selected, drive);
    };
    showLocal();

    while (alive()) {
        uint32_t b = buttons();
        int before = selected, count = labels.size();
        if (count) {
            if (b & VPAD_BUTTON_UP) selected = (selected + count - 1) % count;
            if (b & VPAD_BUTTON_DOWN) selected = (selected + 1) % count;
            if (b & VPAD_BUTTON_LEFT) selected = selected >= 12 ? selected - 12 : 0;
            if (b & VPAD_BUTTON_RIGHT) selected = selected + 12 < count ? selected + 12 : count - 1;
        }
        if ((b & VPAD_BUTTON_A) && count) {
            if (drive) download(cfg, remote[selected]);
            else upload(cfg, local[selected]);
            waitBack();
            if (alive()) draw(labels, selected, drive);
        } else if (b & VPAD_BUTTON_X) {
            if (drive) {
                showLocal();
            } else if (listDrive(cfg, remote)) {
                drive = true;
                selected = 0;
                labels.clear();
                for (const auto& f : remote) labels.push_back(f.name);
                draw(labels, selected, drive);
            } else {
                waitBack();
                if (alive()) draw(labels, selected, drive);
            }
        } else if (b & VPAD_BUTTON_Y) {
            remove(TOKEN_FILE);
            say("Cuenta olvidada en esta consola.");
        } else if (selected != before) {
            draw(labels, selected, drive);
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
