// All lyd på gården, regnet ut i ren C++ uten lydfiler
#pragma once
#include <vector>

namespace klang
{
constexpr int TAKT = 44100;
enum class Effekt : int { Klikk, Hakk, Stein, Knus, Vann, Fyll, Ljaa, Saa, Plukk, Mynt, Kjop, Nivaa, Hone, Hjerte, Sov, Morgen, Feil, Antall };
int Utgaver(Effekt e);
std::vector<float> Lag(Effekt e, int utgave); // mono, -1 til 1

/** Bakgrunnen: rolig musikk, vind, fugler om dagen og sirisser om natten. */
class Bakgrunn
{
public:
	float natt = 0.0f, musikk = 1.0f; // 0 til 1. Glir dit de settes
	void Fyll(float* ut, int antall); // stereo
private:
	double t = 0.0, kvitt = 3.0, fase = 0.0; int kvitter = 0; float n = 0.0f, m = 0.0f, lav = 0.0f; unsigned fro = 22222u; float ekko[2][30000] = {}; int e = 0; float side = 0.5f, hoyde = 1.0f;
};
}
