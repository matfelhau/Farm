#include "Kart.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <sstream>

namespace skift
{
std::map<std::string, Fot> FOTER;
bool Kart::Les(const std::vector<uint8_t>& d)
{
	if (d.size() < 8) return false; cb = d[0] | d[1] << 8; ch = d[2] | d[3] << 8; const size_t t = d[4] | d[5] << 8 | d[6] << 16 | static_cast<size_t>(d[7]) << 24, n = static_cast<size_t>(cb) * ch, p = n * CELLE * CELLE; if (d.size() != 8 + t + n * 7 + p * 6) return false;
	const uint8_t* q = &d[8 + t]; const auto Ta = [&](std::vector<uint8_t>& v, size_t m) { v.assign(q, q + m); q += m; }; Ta(slag, n); Ta(rom, n); Ta(fot, n); Ta(sone, n); Ta(lys, n * 3);
	for (auto* s : {&bakke, &tak}) { *s = std::make_shared<std::vector<uint32_t>>(); auto* v = s->get(); v->resize(p); for (size_t i = 0; i < p; ++i, q += 3) (*v)[i] = static_cast<uint32_t>(q[0] << 16 | q[1] << 8 | q[2]); }
	std::istringstream inn(std::string(d.begin() + 8, d.begin() + 8 + static_cast<long>(t))); std::string l;
	while (std::getline(inn, l))
	{
		std::istringstream s(l); std::vector<std::string> o; std::string a; while (s >> a) o.push_back(a); if (o.empty()) continue;
		if (o[0] == "O") ting.push_back({o[1], std::stod(o[2]), std::stod(o[3]), o[4] == "1"}); else if (o[0] == "D") { Dor q2; q2.slag = o[1]; q2.x = std::stod(o[2]); q2.y = std::stod(o[3]); q2.b = std::stoi(o[4]); q2.laas = std::stoi(o[5]); dorer.push_back(q2); }
		else if (o[0] == "R") { std::string& r = romnavn[std::stoi(o[1]) & 255]; for (size_t i = 2; i < o.size(); ++i) r += (i > 2 ? " " : "") + o[i]; } else linjer.push_back(o);
	}
	for (Dor& q2 : dorer) SettDor(q2, false); return true;
}
void Kart::SettDor(Dor& d, bool aapen)
{
	d.aapen = aapen; const int x0 = static_cast<int>(d.x - d.b / 2) / CELLE, y1 = static_cast<int>(d.y) / CELLE; for (int y = y1 - 2; y < y1; ++y) for (int x = x0; x < x0 + d.b / CELLE; ++x) if (Inne(x, y)) slag[static_cast<size_t>(y) * cb + x] = aapen ? FRI : DOR; for (int n = 1; n <= 10; ++n) for (int x = x0; x < x0 + d.b / CELLE; ++x) if (Inne(x, y1 - n)) fot[static_cast<size_t>(y1 - n) * cb + x] = static_cast<uint8_t>(aapen ? 0 : n); // en lukket dør ses i hele sin høyde
}
double Kart::Straale(double x, double y, double dx, double dy, double lengst) const
{
	int i = static_cast<int>(std::floor(x / CELLE)), j = static_cast<int>(std::floor(y / CELLE)); const int si = dx > 0 ? 1 : -1, sj = dy > 0 ? 1 : -1; const double ux = dx == 0 ? 1e9 : std::abs(CELLE / dx), uy = dy == 0 ? 1e9 : std::abs(CELLE / dy);
	double tx = dx == 0 ? 1e9 : ((dx > 0 ? (i + 1) * CELLE - x : x - i * CELLE) / std::abs(dx)), ty = dy == 0 ? 1e9 : ((dy > 0 ? (j + 1) * CELLE - y : y - j * CELLE) / std::abs(dy)), t = 0;
	while (t < lengst) { if (tx < ty) { t = tx; tx += ux; i += si; } else { t = ty; ty += uy; j += sj; } if (Stenger(Slag(i, j))) return std::min(t, lengst); } return lengst;
}
bool Kart::FriSikt(double x0, double y0, double x1, double y1) const { const double dx = x1 - x0, dy = y1 - y0, l = std::hypot(dx, dy); return l < 1 || Straale(x0, y0, dx / l, dy / l, l) >= l - 0.01; }
}
