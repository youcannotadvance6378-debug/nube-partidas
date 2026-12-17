#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Decodifica un TGA de color (24 o 32 bits, con o sin RLE) a RGBA
bool decodeTga(const std::string& data, std::vector<uint8_t>& rgba, int& width, int& height);
