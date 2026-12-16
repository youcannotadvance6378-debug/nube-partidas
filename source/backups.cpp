#include "backups.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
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
        out.push_back({path, title + " - " + where, title + " - " + where});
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
struct Entry { std::string name; uint32_t crc, packed, size, offset; uint16_t method; };

void put16(FILE* f, uint32_t v) { fputc(v & 255, f); fputc((v >> 8) & 255, f); }
void put32(FILE* f, uint32_t v) { put16(f, v & 0xFFFF); put16(f, v >> 16); }

// Campos comunes a la cabecera local y al indice central
void common(FILE* f, const Entry& e) {
    put16(f, 20); put16(f, 0x800); put16(f, e.method); put16(f, 0); put16(f, 0x21);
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
        Entry e{folder ? name + "/" : name, 0, 0, 0, (uint32_t)ftell(zip), 0};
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
               const std::function<bool()>& keepGoing, std::string& error) {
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
    if (!ok) remove(zipPath.c_str());
    return ok;
}
