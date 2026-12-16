#pragma once
#include <functional>
#include <string>

struct DeviceCode { std::string device_code, user_code, url; int interval = 5, expires = 0; };
enum class Poll { Ok, Pending, SlowDown, Failed };
enum class Refresh { Ok, Expired, Failed };
// Recibe el porcentaje subido; devolver false cancela
using Progress = std::function<bool(int)>;

struct Config {
    std::string client_id, client_secret, ca_path;
    std::string auth_base = "https://oauth2.googleapis.com";
    std::string api_base = "https://www.googleapis.com";
};

bool requestCode(const Config&, DeviceCode&, std::string& error);
Poll pollToken(const Config&, const DeviceCode&, std::string& access, std::string& refresh, std::string& error);
Refresh refreshToken(const Config&, const std::string& refresh, std::string& access, std::string& error);
// Devuelve el id de la carpeta, creandola si no existe
bool ensureFolder(const Config&, const std::string& access, const std::string& name,
                  std::string& id, std::string& error);
bool uploadFile(const Config&, const std::string& access, const std::string& folderId,
                const std::string& name, const std::string& path, const Progress&, std::string& error);
