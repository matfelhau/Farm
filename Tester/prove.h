#pragma once
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
inline int feil = 0, antall = 0;
#define SJEKK(u) do { ++antall; if (!(u)) { ++feil; std::printf("FEIL linje %d: %s\n", __LINE__, #u); } } while (0)
inline std::string LesFil(const char* f) { std::ifstream s(f, std::ios::binary); return {std::istreambuf_iterator<char>(s), {}}; }
inline int Ferdig() { std::printf("%d feil av %d\n", feil, antall); return feil ? 1 : 0; }
