#include "tga.h"

bool decodeTga(const std::string& data, std::vector<uint8_t>& rgba, int& width, int& height) {
    if (data.size() < 18) return false;
    const uint8_t* d = reinterpret_cast<const uint8_t*>(data.data());
    int type = d[2], depth = d[16], w = d[12] | d[13] << 8, h = d[14] | d[15] << 8;
    if ((type != 2 && type != 10) || (depth != 24 && depth != 32) || w < 1 || h < 1 || w > 512 || h > 512)
        return false;
    const int bytes = depth / 8;
    size_t p = 18 + d[0];
    if (d[1]) p += (d[5] | d[6] << 8) * ((d[7] + 7) / 8);
    rgba.assign((size_t)w * h * 4, 255);
    const bool topDown = d[17] & 0x20;
    int done = 0, run = 0;
    bool repeat = false;
    while (done < w * h) {
        if (type == 10 && run == 0) {
            if (p >= data.size()) return false;
            repeat = d[p] & 0x80;
            run = (d[p++] & 0x7F) + 1;
        }
        if (p + bytes > data.size()) return false;
        int y = done / w, x = done % w;
        uint8_t* out = &rgba[((size_t)(topDown ? y : h - 1 - y) * w + x) * 4];
        out[0] = d[p + 2];
        out[1] = d[p + 1];
        out[2] = d[p];
        if (bytes == 4) out[3] = d[p + 3];
        ++done;
        if (type == 10) {
            --run;
            if (!repeat || run == 0) p += bytes;
        } else {
            p += bytes;
        }
    }
    width = w;
    height = h;
    return true;
}
