#include "drive.h"
#include <cstdio>
#include <cstdlib>
#include <strings.h>
#include <curl/curl.h>

static size_t collect(char* p, size_t s, size_t n, void* out) {
    static_cast<std::string*>(out)->append(p, s * n);
    return s * n;
}

struct Response { long status = 0; std::string body, location, error; };

static size_t header(char* p, size_t s, size_t n, void* out) {
    std::string line(p, s * n);
    if (line.size() > 9 && strncasecmp(line.c_str(), "location:", 9) == 0) {
        size_t a = line.find_first_not_of(' ', 9), b = line.find_last_not_of("\r\n ");
        static_cast<std::string*>(out)->assign(line, a, b - a + 1);
    }
    return s * n;
}

static size_t writeFile(char* p, size_t s, size_t n, void* f) {
    return fwrite(p, 1, s * n, static_cast<FILE*>(f));
}

static size_t readFile(char* p, size_t s, size_t n, void* f) {
    return fread(p, 1, s * n, static_cast<FILE*>(f));
}

static int onProgress(void* data, curl_off_t dltotal, curl_off_t dlnow, curl_off_t total, curl_off_t now) {
    if (dltotal > total) { total = dltotal; now = dlnow; }
    const Progress& cb = *static_cast<const Progress*>(data);
    return cb(total > 0 ? (int)(now * 100 / total) : 0) ? 0 : 1;
}

struct Request {
    std::string url, body, type, token;
    bool post = false;
    std::string extra;
    FILE* file = nullptr;
    long fileSize = 0;
    const Progress* progress = nullptr;
    FILE* save = nullptr;
};

static Response http(const Config& c, const Request& q) {
    Response r;
    CURL* h = curl_easy_init();
    if (!h) { r.error = "no se pudo iniciar curl"; return r; }
    curl_slist* headers = nullptr;
    if (!q.type.empty()) headers = curl_slist_append(headers, ("Content-Type: " + q.type).c_str());
    if (!q.token.empty()) headers = curl_slist_append(headers, ("Authorization: Bearer " + q.token).c_str());
    if (!q.extra.empty()) headers = curl_slist_append(headers, q.extra.c_str());
    curl_easy_setopt(h, CURLOPT_URL, q.url.c_str());
    curl_easy_setopt(h, CURLOPT_HTTPHEADER, headers);
    if (q.post) {
        curl_easy_setopt(h, CURLOPT_POSTFIELDS, q.body.data());
        curl_easy_setopt(h, CURLOPT_POSTFIELDSIZE, (long)q.body.size());
    }
    if (q.file) {
        curl_easy_setopt(h, CURLOPT_UPLOAD, 1L);
        curl_easy_setopt(h, CURLOPT_READFUNCTION, readFile);
        curl_easy_setopt(h, CURLOPT_READDATA, q.file);
        curl_easy_setopt(h, CURLOPT_INFILESIZE_LARGE, (curl_off_t)q.fileSize);
    }
    if (q.progress) {
        curl_easy_setopt(h, CURLOPT_XFERINFOFUNCTION, onProgress);
        curl_easy_setopt(h, CURLOPT_XFERINFODATA, q.progress);
        curl_easy_setopt(h, CURLOPT_NOPROGRESS, 0L);
    }
    if (q.save) {
        curl_easy_setopt(h, CURLOPT_WRITEFUNCTION, writeFile);
        curl_easy_setopt(h, CURLOPT_WRITEDATA, q.save);
        curl_easy_setopt(h, CURLOPT_FAILONERROR, 1L);
    } else {
        curl_easy_setopt(h, CURLOPT_WRITEFUNCTION, collect);
        curl_easy_setopt(h, CURLOPT_WRITEDATA, &r.body);
    }
    curl_easy_setopt(h, CURLOPT_HEADERFUNCTION, header);
    curl_easy_setopt(h, CURLOPT_HEADERDATA, &r.location);
    curl_easy_setopt(h, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(h, CURLOPT_LOW_SPEED_LIMIT, 1L);
    curl_easy_setopt(h, CURLOPT_LOW_SPEED_TIME, 60L);
    if (!c.ca_path.empty()) curl_easy_setopt(h, CURLOPT_CAINFO, c.ca_path.c_str());
    CURLcode code = curl_easy_perform(h);
    if (code != CURLE_OK) r.error = curl_easy_strerror(code);
    else curl_easy_getinfo(h, CURLINFO_RESPONSE_CODE, &r.status);
    curl_slist_free_all(headers);
    curl_easy_cleanup(h);
    return r;
}

static Response post(const Config& c, const std::string& url, const std::string& body,
                     const std::string& type, const std::string& token = "",
                     const std::string& extra = "") {
    Request q;
    q.url = url; q.body = body; q.type = type; q.token = token; q.extra = extra; q.post = true;
    return http(c, q);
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
        if (json[p] == '\\' && p + 1 < json.size()) {
            ++p;
            if (json[p] == 'u' && p + 4 < json.size()) {
                unsigned c = strtoul(json.substr(p + 1, 4).c_str(), nullptr, 16);
                p += 4;
                if (c < 0x80) out += (char)c;
                else if (c < 0x800) { out += (char)(0xC0 | c >> 6); out += (char)(0x80 | (c & 63)); }
                else { out += (char)(0xE0 | c >> 12); out += (char)(0x80 | ((c >> 6) & 63)); out += (char)(0x80 | (c & 63)); }
                continue;
            }
        }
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

Poll pollToken(const Config& c, const DeviceCode& d, std::string& access, std::string& refresh,
               std::string& error) {
    Response r = post(c, c.auth_base + "/token",
        "client_id=" + encode(c.client_id) + "&client_secret=" + encode(c.client_secret) +
        "&device_code=" + encode(d.device_code) +
        "&grant_type=" + encode("urn:ietf:params:oauth:grant-type:device_code"), FORM);
    access = field(r.body, "access_token");
    if (r.status == 200 && !access.empty()) {
        refresh = field(r.body, "refresh_token");
        return Poll::Ok;
    }
    std::string code = field(r.body, "error");
    if (code == "authorization_pending") return Poll::Pending;
    if (code == "slow_down") return Poll::SlowDown;
    error = describe(r);
    return Poll::Failed;
}

Refresh refreshToken(const Config& c, const std::string& refresh, std::string& access, std::string& error) {
    Response r = post(c, c.auth_base + "/token",
        "client_id=" + encode(c.client_id) + "&client_secret=" + encode(c.client_secret) +
        "&refresh_token=" + encode(refresh) + "&grant_type=refresh_token", FORM);
    access = field(r.body, "access_token");
    if (r.status == 200 && !access.empty()) return Refresh::Ok;
    error = describe(r);
    return field(r.body, "error") == "invalid_grant" ? Refresh::Expired : Refresh::Failed;
}

static std::string quote(const std::string& s) {
    std::string out = "\"";
    for (unsigned char ch : s) {
        if (ch == '"' || ch == '\\') out += '\\';
        out += ch < 32 ? ' ' : (char)ch;
    }
    return out + "\"";
}

// Texto entre comillas simples para una consulta de Drive
static std::string term(const std::string& s) {
    std::string out = "'";
    for (char ch : s) {
        if (ch == '\'' || ch == '\\') out += '\\';
        out += ch;
    }
    return out + "'";
}

bool ensureFolder(const Config& c, const std::string& access, const std::string& name,
                  const std::string& parent, std::string& id, std::string& error) {
    const std::string type = "application/vnd.google-apps.folder";
    std::string query = "name=" + term(name) + " and mimeType='" + type + "' and trashed=false";
    if (!parent.empty()) query += " and " + term(parent) + " in parents";
    Request q;
    q.url = c.api_base + "/drive/v3/files?q=" + encode(query);
    q.token = access;
    Response r = http(c, q);
    if (r.status != 200) { error = describe(r); return false; }
    id = field(r.body, "id");
    if (!id.empty()) return true;
    std::string body = "{\"name\":" + quote(name) + ",\"mimeType\":" + quote(type);
    if (!parent.empty()) body += ",\"parents\":[" + quote(parent) + "]";
    r = post(c, c.api_base + "/drive/v3/files", body + "}", "application/json; charset=UTF-8", access);
    id = field(r.body, "id");
    if (r.status == 200 && !id.empty()) return true;
    error = describe(r);
    return false;
}

// Subida reanudable de Drive: primero los datos del archivo, despues su contenido
bool uploadFile(const Config& c, const std::string& access, const std::string& folderId,
                const std::string& name, const std::string& path, const Tags& tags,
                const Progress& progress, std::string& error) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) { error = "no se pudo abrir el ZIP"; return false; }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    Response r = post(c, c.api_base + "/upload/drive/v3/files?uploadType=resumable",
        "{\"name\":" + quote(name) + ",\"parents\":[" + quote(folderId) + "],\"appProperties\":{\"titleId\":" +
            quote(tags.titleId) + ",\"huella\":" + quote(tags.fingerprint) + "}}",
        "application/json; charset=UTF-8", access, "X-Upload-Content-Type: application/zip");
    if (r.status != 200 || r.location.empty()) {
        error = describe(r);
        fclose(f);
        return false;
    }
    Request q;
    q.url = r.location; q.token = access; q.file = f; q.fileSize = size; q.progress = &progress;
    r = http(c, q);
    fclose(f);
    if ((r.status == 200 || r.status == 201) && !field(r.body, "id").empty()) return true;
    error = describe(r);
    return false;
}

// Recorre los objetos de la lista "files" respetando textos y objetos anidados
static void parseFiles(const std::string& body, std::vector<RemoteFile>& files) {
    size_t p = body.find("\"files\"");
    if (p == std::string::npos) return;
    p = body.find('[', p);
    bool text = false;
    int depth = 0;
    size_t start = 0;
    for (; p < body.size(); ++p) {
        char ch = body[p];
        if (text) {
            if (ch == '\\') ++p;
            else if (ch == '"') text = false;
        } else if (ch == '"') {
            text = true;
        } else if (ch == '{') {
            if (depth++ == 0) start = p;
        } else if (ch == '}') {
            if (--depth == 0) {
                std::string item = body.substr(start, p - start + 1);
                RemoteFile f{field(item, "id"), field(item, "name"), field(item, "titleId"), field(item, "huella")};
                if (!f.id.empty() && f.name.size() > 4 && f.name.compare(f.name.size() - 4, 4, ".zip") == 0)
                    files.push_back(f);
            }
        } else if (ch == ']' && depth == 0) {
            break;
        }
    }
}

bool listFiles(const Config& c, const std::string& access, std::vector<RemoteFile>& files, std::string& error) {
    std::string page;
    files.clear();
    do {
        Request q;
        q.url = c.api_base + "/drive/v3/files?pageSize=1000&orderBy=createdTime%20desc&fields=" +
            encode("nextPageToken,files(id,name,appProperties)") + "&q=" +
            encode("trashed=false and mimeType!='application/vnd.google-apps.folder'");
        if (!page.empty()) q.url += "&pageToken=" + encode(page);
        q.token = access;
        Response r = http(c, q);
        if (r.status != 200) { error = describe(r); return false; }
        parseFiles(r.body, files);
        page = field(r.body, "nextPageToken");
    } while (!page.empty() && files.size() < 5000);
    return true;
}

bool downloadFile(const Config& c, const std::string& access, const std::string& id,
                  const std::string& path, const Progress& progress, std::string& error) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) { error = "no se pudo escribir en la SD"; return false; }
    Request q;
    q.url = c.api_base + "/drive/v3/files/" + encode(id) + "?alt=media";
    q.token = access; q.save = f; q.progress = &progress;
    Response r = http(c, q);
    bool saved = fclose(f) == 0;
    if (r.error.empty() && r.status == 200 && saved) return true;
    error = !r.error.empty() ? r.error : saved ? "HTTP " + std::to_string(r.status) : "no queda espacio en la SD";
    remove(path.c_str());
    return false;
}
