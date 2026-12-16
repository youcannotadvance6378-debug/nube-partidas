#include "drive.h"
#include <cstdlib>
#include <curl/curl.h>

static size_t collect(char* p, size_t s, size_t n, void* out) {
    static_cast<std::string*>(out)->append(p, s * n);
    return s * n;
}

static Response post(const Config& c, const std::string& url, const std::string& body,
                     const std::string& type, const std::string& token = "") {
    Response r;
    CURL* h = curl_easy_init();
    if (!h) { r.error = "no se pudo iniciar curl"; return r; }
    curl_slist* headers = curl_slist_append(nullptr, ("Content-Type: " + type).c_str());
    if (!token.empty())
        headers = curl_slist_append(headers, ("Authorization: Bearer " + token).c_str());
    curl_easy_setopt(h, CURLOPT_URL, url.c_str());
    curl_easy_setopt(h, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(h, CURLOPT_POSTFIELDS, body.data());
    curl_easy_setopt(h, CURLOPT_POSTFIELDSIZE, (long)body.size());
    curl_easy_setopt(h, CURLOPT_WRITEFUNCTION, collect);
    curl_easy_setopt(h, CURLOPT_WRITEDATA, &r.body);
    curl_easy_setopt(h, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(h, CURLOPT_TIMEOUT, 60L);
    if (!c.ca_path.empty()) curl_easy_setopt(h, CURLOPT_CAINFO, c.ca_path.c_str());
    CURLcode code = curl_easy_perform(h);
    if (code != CURLE_OK) r.error = curl_easy_strerror(code);
    else curl_easy_getinfo(h, CURLINFO_RESPONSE_CODE, &r.status);
    curl_slist_free_all(headers);
    curl_easy_cleanup(h);
    return r;
}

// Lectura minima de JSON plano: suficiente para las respuestas de OAuth.
static std::string field(const std::string& json, const std::string& key) {
    size_t p = json.find("\"" + key + "\"");
    if (p == std::string::npos) return "";
    p = json.find(':', p);
    if (p == std::string::npos) return "";
    p = json.find_first_not_of(" \t\r\n", p + 1);
    if (p == std::string::npos) return "";
    if (json[p] != '"') return json.substr(p, json.find_first_of(",}\r\n", p) - p);
    std::string out;
    for (++p; p < json.size() && json[p] != '"'; ++p) {
        if (json[p] == '\\' && p + 1 < json.size()) ++p;
        out += json[p];
    }
    return out;
}

static std::string encode(const std::string& s) {
    const char* hex = "0123456789ABCDEF";
    std::string out;
    for (unsigned char c : s) {
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out += (char)c;
        else { out += '%'; out += hex[c >> 4]; out += hex[c & 15]; }
    }
    return out;
}

static std::string describe(const Response& r) {
    if (!r.error.empty()) return r.error;
    std::string e = field(r.body, "error_description");
    if (e.empty()) e = field(r.body, "message");
    if (e.empty()) e = field(r.body, "error");
    return "HTTP " + std::to_string(r.status) + " " + e;
}

static const char* FORM = "application/x-www-form-urlencoded";

bool requestCode(const Config& c, DeviceCode& d, std::string& error) {
    Response r = post(c, c.auth_base + "/device/code",
        "client_id=" + encode(c.client_id) +
        "&scope=" + encode("https://www.googleapis.com/auth/drive.file"), FORM);
    d.device_code = field(r.body, "device_code");
    d.user_code = field(r.body, "user_code");
    d.url = field(r.body, "verification_url");
    d.expires = atoi(field(r.body, "expires_in").c_str());
    int interval = atoi(field(r.body, "interval").c_str());
    if (interval > 0) d.interval = interval;
    if (r.status == 200 && !d.device_code.empty() && !d.user_code.empty()) return true;
    error = describe(r);
    return false;
}

Poll pollToken(const Config& c, const DeviceCode& d, std::string& token, std::string& error) {
    Response r = post(c, c.auth_base + "/token",
        "client_id=" + encode(c.client_id) + "&client_secret=" + encode(c.client_secret) +
        "&device_code=" + encode(d.device_code) +
        "&grant_type=" + encode("urn:ietf:params:oauth:grant-type:device_code"), FORM);
    token = field(r.body, "access_token");
    if (r.status == 200 && !token.empty()) return Poll::Ok;
    std::string code = field(r.body, "error");
    if (code == "authorization_pending") return Poll::Pending;
    if (code == "slow_down") return Poll::SlowDown;
    error = describe(r);
    return Poll::Failed;
}

bool uploadZip(const Config& c, const std::string& token, const std::string& name,
               const std::string& data, std::string& error) {
    const std::string b = "nube-partidas-limite-7f3a";
    std::string body = "--" + b + "\r\nContent-Type: application/json; charset=UTF-8\r\n\r\n"
        "{\"name\":\"" + name + "\"}\r\n--" + b + "\r\nContent-Type: application/zip\r\n\r\n";
    body += data;
    body += "\r\n--" + b + "--\r\n";
    Response r = post(c, c.api_base + "/upload/drive/v3/files?uploadType=multipart", body,
                      "multipart/related; boundary=" + b, token);
    if (r.status == 200 && !field(r.body, "id").empty()) return true;
    error = describe(r);
    return false;
}
