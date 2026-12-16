#pragma once
#include <string>

struct Response { long status = 0; std::string body; std::string error; };
struct DeviceCode { std::string device_code, user_code, url; int interval = 5, expires = 0; };
enum class Poll { Ok, Pending, SlowDown, Failed };

struct Config {
    std::string client_id, client_secret, ca_path;
    std::string auth_base = "https://oauth2.googleapis.com";
    std::string api_base = "https://www.googleapis.com";
};

bool requestCode(const Config&, DeviceCode&, std::string& error);
Poll pollToken(const Config&, const DeviceCode&, std::string& access_token, std::string& error);
bool uploadZip(const Config&, const std::string& access_token, const std::string& name,
               const std::string& data, std::string& error);
