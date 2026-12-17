#include "backups.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <zlib.h>

static bool isDir(const std::string& p) {
    struct stat s;
    return stat(p.c_str(), &s) == 0 && S_ISDIR(s.st_mode);
}

static std::vector<std::string> entries(const std::string& dir) {
    std::vector<std::string> out;
    if (DIR* d = opendir(dir.c_str())) {
        while (dirent* e = readdir(d)) {
            std::string n = e->d_name;
            if (n != "." && n != "..") out.push_back(n);
        }
        closedir(d);
    }
    std::sort(out.begin(), out.end());
    return out;
}

// Extrae un valor de texto de savemiiMeta.json
static std::string meta(const std::string& file, const std::string& key) {
    FILE* f = fopen(file.c_str(), "rb");
    if (!f) return "";
    char buf[2048];
    std::string s(buf, fread(buf, 1, sizeof buf, f));
    fclose(f);
    size_t p = s.find("\"" + key + "\"");
    if (p == std::string::npos) return "";
    p = s.find('"', s.find(':', p));
    if (p == std::string::npos) return "";
    size_t end = s.find('"', p + 1);
    return end == std::string::npos ? "" : s.substr(p + 1, end - p - 1);
}

static void addGame(std::vector<Backup>& out, const std::string& dir, const std::string& game,
                    const std::string& batch) {
    for (const auto& slot : entries(dir)) {
        std::string path = dir + "/" + slot;
        if (slot.find_first_not_of("0123456789") != std::string::npos || !isDir(path)) continue;
        std::string title = meta(path + "/savemiiMeta.json", "shortName");
        if (title.empty()) title = game;
        std::string where = batch.empty() ? "ranura " + slot : "lote " + batch + " ranura " + slot;
        std::string id = meta(path + "/savemiiMeta.json", "highID") + meta(path + "/savemiiMeta.json", "lowID");
        if (id.size() != 16) id.clear();
        out.push_back({path, title + " - " + where, title + " - " + where, title, where, id});
    }
}

std::vector<Backup> listBackups(const std::string& root) {
    std::vector<Backup> out;
    for (const auto& game : entries(root))
        if (game != "batch" && isDir(root + "/" + game)) addGame(out, root + "/" + game, game, "");
    for (const auto& date : entries(root + "/batch"))
        for (const auto& game : entries(root + "/batch/" + date))
            addGame(out, root + "/batch/" + date + "/" + game, game, date);
    return out;
}

namespace {
struct Entry { std::string name; uint32_t crc, packed, size, offset; uint16_t method, time, date; };

void put16(FILE* f, uint32_t v) { fputc(v & 255, f); fputc((v >> 8) & 255, f); }
void put32(FILE* f, uint32_t v) { put16(f, v & 0xFFFF); put16(f, v >> 16); }

// Campos comunes a la cabecera local y al indice central
void common(FILE* f, const Entry& e) {
    put16(f, 20); put16(f, 0x800); put16(f, e.method); put16(f, e.time); put16(f, e.date);
    put32(f, e.crc); put32(f, e.packed); put32(f, e.size);
    put16(f, e.name.size()); put16(f, 0);
}

void localHeader(FILE* f, const Entry& e) {
    put32(f, 0x04034b50);
    common(f, e);
    fwrite(e.name.data(), 1, e.name.size(), f);
}

bool addFile(FILE* zip, const std::string& path, Entry& e,
             const std::function<bool()>& keepGoing, std::string& error) {
    FILE* in = fopen(path.c_str(), "rb");
    if (!in) { error = "no se pudo leer " + e.name; return false; }
    z_stream z{};
    if (deflateInit2(&z, Z_DEFAULT_COMPRESSION, Z_DEFLATED, -15, 8, Z_DEFAULT_STRATEGY) != Z_OK) {
        fclose(in); error = "no se pudo iniciar la compresion"; return false;
    }
    std::vector<unsigned char> src(64 * 1024), dst(64 * 1024);
    e.method = 8;
    localHeader(zip, e);
    bool ok = true;
    int flush = Z_NO_FLUSH;
    while (ok && flush != Z_FINISH) {
        if (!keepGoing()) { error = "cancelado"; ok = false; break; }
        size_t n = fread(src.data(), 1, src.size(), in);
        if (ferror(in)) { error = "error al leer " + e.name; ok = false; break; }
        flush = feof(in) ? Z_FINISH : Z_NO_FLUSH;
        e.crc = crc32(e.crc, src.data(), n);
        e.size += n;
        z.next_in = src.data();
        z.avail_in = n;
        do {
            z.next_out = dst.data();
            z.avail_out = dst.size();
            deflate(&z, flush);
            size_t made = dst.size() - z.avail_out;
            if (fwrite(dst.data(), 1, made, zip) != made) { error = "no queda espacio en la SD"; ok = false; }
            e.packed += made;
        } while (ok && z.avail_out == 0);
    }
    deflateEnd(&z);
    fclose(in);
    if (!ok) return false;
    long end = ftell(zip);
    fseek(zip, e.offset, SEEK_SET);
    localHeader(zip, e);
    fseek(zip, end, SEEK_SET);
    return true;
}

bool walk(FILE* zip, const std::string& base, const std::string& rel, std::vector<Entry>& done,
          const std::function<bool()>& keepGoing, std::string& error, int depth) {
    std::string dir = rel.empty() ? base : base + "/" + rel;
    if (depth > 32 || !isDir(dir)) { error = "carpeta no valida"; return false; }
    for (const auto& n : entries(dir)) {
        std::string name = rel.empty() ? n : rel + "/" + n;
        std::string path = base + "/" + name;
        bool folder = isDir(path);
        Entry e{folder ? name + "/" : name, 0, 0, 0, (uint32_t)ftell(zip), 0, 0, 0x21};
        struct stat info;
        if (stat(path.c_str(), &info) == 0) {
            if (tm* t = localtime(&info.st_mtime)) {
                if (t->tm_year >= 80) {
                    e.time = t->tm_hour << 11 | t->tm_min << 5 | t->tm_sec / 2;
                    e.date = (t->tm_year - 80) << 9 | (t->tm_mon + 1) << 5 | t->tm_mday;
                }
            }
        }
        if (folder) {
            localHeader(zip, e);
            done.push_back(e);
            if (!walk(zip, base, name, done, keepGoing, error, depth + 1)) return false;
        } else {
            if (!addFile(zip, path, e, keepGoing, error)) return false;
            done.push_back(e);
        }
        if (done.size() > 65000 || ftell(zip) > 0x7FFF0000L) { error = "copia demasiado grande"; return false; }
    }
    return true;
}
}

bool zipFolder(const std::string& folder, const std::string& zipPath,
               const std::function<bool()>& keepGoing, std::string& error, std::string* fingerprint) {
    FILE* zip = fopen(zipPath.c_str(), "wb");
    if (!zip) { error = "no se pudo crear el ZIP en la SD"; return false; }
    std::vector<Entry> done;
    bool ok = walk(zip, folder, "", done, keepGoing, error, 0);
    if (ok && done.empty()) { error = "la copia esta vacia"; ok = false; }
    if (ok) {
        uint32_t start = ftell(zip);
        for (const auto& e : done) {
            put32(zip, 0x02014b50);
            put16(zip, 20);
            common(zip, e);
            put16(zip, 0); put16(zip, 0); put16(zip, 0); put32(zip, 0);
            put32(zip, e.offset);
            fwrite(e.name.data(), 1, e.name.size(), zip);
        }
        uint32_t size = ftell(zip) - start;
        put32(zip, 0x06054b50); put16(zip, 0); put16(zip, 0);
        put16(zip, done.size()); put16(zip, done.size());
        put32(zip, size); put32(zip, start); put16(zip, 0);
    }
    if (ferror(zip) && ok) { error = "error al escribir el ZIP"; ok = false; }
    if (fclose(zip) != 0 && ok) { error = "error al guardar el ZIP"; ok = false; }
    if (ok && fingerprint) {
        uint32_t a = 0, b = 0, total = 0;
        for (const auto& e : done) {
            a = crc32(a, (const unsigned char*)e.name.data(), e.name.size());
            unsigned char v[8];
            for (int i = 0; i < 4; ++i) { v[i] = e.crc >> (i * 8); v[4 + i] = e.size >> (i * 8); }
            b = crc32(b, v, 8);
            total += e.size;
        }
        char text[32];
        snprintf(text, sizeof text, "%08x%08x%08x", (unsigned)a, (unsigned)b, (unsigned)total);
        *fingerprint = text;
    }
    if (!ok) remove(zipPath.c_str());
    return ok;
}

namespace {
uint32_t get16(const unsigned char* p) { return p[0] | p[1] << 8; }
uint32_t get32(const unsigned char* p) { return get16(p) | get16(p + 2) << 16; }

// Rechaza rutas que podrian escribir fuera de la carpeta de destino
bool safeName(const std::string& n) {
    if (n.empty() || n[0] == '/' || n.find('\\') != std::string::npos || n.find(':') != std::string::npos ||
        n.find('\0') != std::string::npos) return false;
    for (size_t a = 0; a < n.size();) {
        size_t b = n.find('/', a);
        if (b == std::string::npos) b = n.size();
        std::string part = n.substr(a, b - a);
        if (part.empty() || part == "." || part == "..") return false;
        a = b + 1;
    }
    return true;
}

void removeTree(const std::string& p) {
    if (isDir(p)) {
        for (const auto& n : entries(p)) removeTree(p + "/" + n);
        rmdir(p.c_str());
    } else {
        remove(p.c_str());
    }
}

void makeParents(const std::string& base, const std::string& name) {
    for (size_t p = name.find('/'); p != std::string::npos; p = name.find('/', p + 1))
        mkdir((base + "/" + name.substr(0, p)).c_str(), 0777);
}

bool extractFile(FILE* zip, const std::string& path, uint16_t method, uint32_t packed, uint32_t size,
                 uint32_t crc, const std::function<bool()>& keepGoing, std::string& error) {
    FILE* out = fopen(path.c_str(), "wb");
    if (!out) { error = "no se pudo escribir en la SD"; return false; }
    z_stream z{};
    if (method == 8 && inflateInit2(&z, -15) != Z_OK) {
        fclose(out); error = "no se pudo descomprimir"; return false;
    }
    std::vector<unsigned char> src(64 * 1024), dst(64 * 1024);
    uint32_t got = 0, sum = 0;
    bool ok = true, finished = false;
    auto write = [&](const unsigned char* data, size_t n) {
        if (n > size - got) { error = "ZIP danado"; return false; }
        if (fwrite(data, 1, n, out) != n) { error = "no queda espacio en la SD"; return false; }
        sum = crc32(sum, data, n);
        got += n;
        return true;
    };
    while (ok && packed > 0 && !finished) {
        if (!keepGoing()) { error = "cancelado"; ok = false; break; }
        size_t n = fread(src.data(), 1, std::min<size_t>(src.size(), packed), zip);
        if (n == 0) { error = "ZIP incompleto"; ok = false; break; }
        packed -= n;
        if (method == 0) { ok = write(src.data(), n); continue; }
        z.next_in = src.data();
        z.avail_in = n;
        do {
            z.next_out = dst.data();
            z.avail_out = dst.size();
            int r = inflate(&z, Z_NO_FLUSH);
            if (r != Z_OK && r != Z_STREAM_END && r != Z_BUF_ERROR) { error = "ZIP danado"; ok = false; break; }
            finished = r == Z_STREAM_END;
            ok = write(dst.data(), dst.size() - z.avail_out);
        } while (ok && !finished && z.avail_out == 0);
    }
    if (method == 8) inflateEnd(&z);
    if (fclose(out) != 0 && ok) { error = "error al guardar en la SD"; ok = false; }
    if (ok && (got != size || sum != crc)) { error = "el archivo descargado esta danado"; ok = false; }
    return ok;
}

bool unzip(const std::string& zipPath, const std::string& dest,
           const std::function<bool()>& keepGoing, std::string& error) {
    FILE* zip = fopen(zipPath.c_str(), "rb");
    if (!zip) { error = "no se pudo abrir el ZIP"; return false; }
    auto fail = [&](const char* why) { if (error.empty()) error = why; fclose(zip); return false; };
    unsigned char h[46];
    // Nuestros ZIP no llevan comentario: el final ocupa los ultimos 22 bytes
    if (fseek(zip, -22, SEEK_END) != 0 || fread(h, 1, 22, zip) != 22 || get32(h) != 0x06054b50)
        return fail("no es un ZIP de Nube Partidas");
    uint32_t count = get16(h + 10), pos = get32(h + 16);
    for (uint32_t i = 0; i < count; ++i) {
        if (fseek(zip, pos, SEEK_SET) != 0 || fread(h, 1, 46, zip) != 46 || get32(h) != 0x02014b50)
            return fail("ZIP danado");
        uint16_t method = get16(h + 10), len = get16(h + 28);
        uint32_t crc = get32(h + 16), packed = get32(h + 20), size = get32(h + 24), offset = get32(h + 42);
        std::string name(len, '\0');
        if (fread(&name[0], 1, len, zip) != len) return fail("ZIP danado");
        pos += 46 + len + get16(h + 30) + get16(h + 32);
        bool folder = !name.empty() && name.back() == '/';
        if (folder) name.pop_back();
        if (!safeName(name) || (method != 0 && method != 8)) return fail("ZIP con contenido no admitido");
        makeParents(dest, name);
        std::string path = dest + "/" + name;
        if (folder) { mkdir(path.c_str(), 0777); continue; }
        unsigned char local[30];
        if (fseek(zip, offset, SEEK_SET) != 0 || fread(local, 1, 30, zip) != 30 || get32(local) != 0x04034b50 ||
            fseek(zip, get16(local + 26) + get16(local + 28), SEEK_CUR) != 0)
            return fail("ZIP danado");
        if (!extractFile(zip, path, method, packed, size, crc, keepGoing, error)) return fail("ZIP danado");
    }
    fclose(zip);
    return true;
}

bool isId(const std::string& s) {
    return s.size() == 8 && s.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos;
}

// SaveMii da prioridad a la carpeta con nombre hexadecimal. Solo se crea una nueva
// si no hay ninguna otra del mismo juego, para no ocultar copias existentes.
std::string gameFolder(const std::string& root, const std::string& high, const std::string& low) {
    std::string byId = root + "/" + high + low;
    if (isDir(byId)) return byId;
    for (const auto& game : entries(root)) {
        std::string dir = root + "/" + game;
        if (game == "batch" || !isDir(dir)) continue;
        for (const auto& slot : entries(dir)) {
            std::string file = dir + "/" + slot + "/savemiiMeta.json";
            if (meta(file, "highID") == high && meta(file, "lowID") == low) return dir;
        }
    }
    return byId;
}
}

bool restoreToFreeSlot(const std::string& zipPath, const std::string& root, const std::string& temp,
                       const std::function<bool()>& keepGoing, std::string& slotPath, std::string& error) {
    removeTree(temp);
    if (mkdir(temp.c_str(), 0777) != 0) { error = "no se pudo crear la carpeta temporal"; return false; }
    bool ok = unzip(zipPath, temp, keepGoing, error);
    if (ok) {
        std::string high = meta(temp + "/savemiiMeta.json", "highID");
        std::string low = meta(temp + "/savemiiMeta.json", "lowID");
        if (!isId(high) || !isId(low)) {
            error = "la copia no indica de que juego es";
            ok = false;
        } else {
            mkdir(root.c_str(), 0777);
            std::string game = gameFolder(root, high, low);
            mkdir(game.c_str(), 0777);
            int slot = 0;
            struct stat info;
            while (slot < 255 && stat((game + "/" + std::to_string(slot)).c_str(), &info) == 0) ++slot;
            slotPath = game + "/" + std::to_string(slot);
            if (slot == 255) { error = "no quedan ranuras libres"; ok = false; }
            else if (rename(temp.c_str(), slotPath.c_str()) != 0) { error = "no se pudo crear la ranura"; ok = false; }
        }
    }
    if (!ok) removeTree(temp);
    return ok;
}
