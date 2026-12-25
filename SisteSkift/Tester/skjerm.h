// Leser det bakte og lagrer bilder, for testene
#pragma once
#include "../Kjerne/Spill.h"
#include <fstream>
#include <iterator>
#include <zlib.h>
inline std::vector<uint8_t> Pakk(const std::string& n) { std::ifstream f("Data/" + n, std::ios::binary); std::vector<uint8_t> z{std::istreambuf_iterator<char>(f), {}}; if (z.size() < 4) return {}; uLongf m = z[0] | z[1] << 8 | z[2] << 16 | static_cast<uLongf>(z[3]) << 24; std::vector<uint8_t> u(m); return uncompress(u.data(), &m, &z[4], z.size() - 4) == Z_OK ? u : std::vector<uint8_t>(); }
inline void Bilde(const skift::Lerret& u, const std::string& fil) { std::ofstream f(fil, std::ios::binary); f << "P6 " << u.b << ' ' << u.h << " 255\n"; std::string r; for (uint32_t p : u.d) { r += static_cast<char>(p >> 16); r += static_cast<char>(p >> 8); r += static_cast<char>(p); } f << r; }
