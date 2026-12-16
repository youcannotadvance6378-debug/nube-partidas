#include <cstdio>
#include <ctime>
#include <string>
#include <curl/curl.h>
#include <coreinit/thread.h>
#include <coreinit/time.h>
#include <vpad/input.h>
#include <whb/log.h>
#include <whb/log_console.h>
#include <whb/proc.h>
#include "drive.h"
#include "testzip.h"

#define APP_DIR "fs:/vol/external01/wiiu/apps/nube-partidas/"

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
        if (!WHBProcIsRunning()) return false;
        VPADStatus pad{};
        VPADReadError err;
        VPADRead(VPAD_CHAN_0, &pad, 1, &err);
        if (err == VPAD_READ_SUCCESS && (pad.trigger & VPAD_BUTTON_B)) return false;
        WHBLogConsoleDraw();
        OSSleepTicks(OSMillisecondsToTicks(100));
    }
    return true;
}

static void run() {
    Config cfg;
    cfg.ca_path = APP_DIR "cacert.pem";
    FILE* f = fopen(APP_DIR "credenciales.txt", "r");
    if (!f) { say("Falta credenciales.txt en la SD."); return; }
    cfg.client_id = readLine(f);
    cfg.client_secret = readLine(f);
    fclose(f);
    if (cfg.client_id.empty() || cfg.client_secret.empty()) {
        say("credenciales.txt necesita dos lineas."); return;
    }

    DeviceCode code;
    std::string error, token;
    say("Conectando con Google...");
    if (!requestCode(cfg, code, error)) { say("Error: " + error); return; }
    say("En tu telefono abre: " + code.url);
    say("Escribe el codigo:   " + code.user_code);
    say("Esperando autorizacion (B para cancelar)");

    int interval = code.interval;
    const OSTime end = OSGetTime() + OSSecondsToTicks(code.expires);
    while (true) {
        if (!wait(interval)) { say("Cancelado."); return; }
        if (OSGetTime() > end) { say("El codigo caduco. Abre la app otra vez."); return; }
        Poll p = pollToken(cfg, code, token, error);
        if (p == Poll::Ok) break;
        if (p == Poll::SlowDown) interval += 5;
        if (p == Poll::Failed) { say("Error: " + error); return; }
    }

    char name[64];
    time_t now = time(nullptr);
    strftime(name, sizeof name, "wiiu-prueba-%Y%m%d-%H%M%S.zip", localtime(&now));
    say("Cuenta vinculada. Subiendo...");
    std::string data(reinterpret_cast<const char*>(TEST_ZIP), sizeof TEST_ZIP);
    if (uploadZip(cfg, token, name, data, error)) say(std::string("Listo: ") + name);
    else say("Error: " + error);
}

int main() {
    WHBProcInit();
    WHBLogConsoleInit();
    curl_global_init(CURL_GLOBAL_DEFAULT);
    say("Nube Partidas - prototipo 0.1");
    run();
    say("Pulsa HOME para salir.");
    while (WHBProcIsRunning()) {
        WHBLogConsoleDraw();
        OSSleepTicks(OSMillisecondsToTicks(100));
    }
    curl_global_cleanup();
    WHBLogConsoleFree();
    WHBProcShutdown();
    return 0;
}
