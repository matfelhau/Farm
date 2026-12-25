// En spiller som styres av maskinen. dyktig fra 0 til 1 er hvor fort den reagerer og hvor godt den sikter
#pragma once
#include "../Kjerne/Verden.h"
#include <algorithm>
#include <cmath>
struct Bot
{
	double dyktig = 0.5; std::vector<std::string> onsker; double til = 1e9; // til: hvor mange sekunder etter alarmen den drar
	double sikt = 0, reak = 0, tenk = 0, fast = 0, fx = 0, fy = 0, side = 1, skudd = 0; int mal = -1; std::vector<std::pair<double, double>> sti; size_t si = 0; double nySti = 0; bool hjem = false; int sist = -1; std::vector<int> hopp; std::mt19937 r{7};
	skift::Inn Tenk(skift::Verden& v, double dt)
	{
		using namespace skift; Inn i; Person& s = v.Jeg(); const auto T = [&](double a, double b) { return std::uniform_real_distribution<double>(a, b)(r); }; const Person* f = nullptr; double fd = 1e9; for (size_t n = 1; n < v.p.size(); ++n) { const Person& q = v.p[n]; if (!q.Fiende() || !q.Lever() || q.vis < 0.5) continue; const double d = std::hypot(q.x - s.x, q.y - s.y); if ((q.sinn == Sinn::Kamp || v.alarm) && d < fd) { fd = d; f = &q; } }
		if (v.alarm && v.tid - v.alarmT > til) hjem = true; if (v.Fylt() >= v.plass) hjem = true; if (s.hp < 35 && !v.bandasjer) hjem = true; double onsket = sikt; reak = f ? reak + dt : 0; skudd -= dt; tenk -= dt;
		if (f) { onsket = std::atan2(f->y - s.y, f->x - s.x); }
		// hvor vil den
		double mx = s.x, my = s.y; if (!hjem) { if (mal < 0 || v.beholdere[static_cast<size_t>(mal)].tom || v.beholdere[static_cast<size_t>(mal)].forlatt) { mal = -1; double b = 1e9; for (const std::string& o : onsker) { for (int n = 0; n < static_cast<int>(v.beholdere.size()); ++n) { const Beholder& q = v.beholdere[static_cast<size_t>(n)]; if (q.tom || q.forlatt || std::find(hopp.begin(), hopp.end(), n) != hopp.end()) continue; const Ting& t = v.k.ting[static_cast<size_t>(q.ting)]; if (t.navn != o) continue; const double d = std::hypot(t.x - s.x, t.y - s.y); if (d < b) { b = d; mal = n; } } if (mal >= 0) break; } if (mal < 0) hjem = true; nySti = 0; fast = 0; } if (mal >= 0) { const Ting& t = v.k.ting[static_cast<size_t>(v.beholdere[static_cast<size_t>(mal)].ting)]; mx = t.x; my = t.y + 10; } } if (hjem) { const Utgang *b = &v.utganger[0], *a = &v.utganger[1]; if (std::hypot(a->x - s.x, a->y - s.y) < std::hypot(b->x - s.x, b->y - s.y)) b = a; mx = b->x; my = b->y + 14; }
		const bool framme = (v.bruk == Bruk::Beholder && v.brukNr == mal && !hjem) || (hjem && v.bruk == Bruk::Utgang) || (v.bruk == Bruk::Dor && v.k.dorer[static_cast<size_t>(v.brukNr)].laas != 3); i.bruk = framme && !(f && fd < 330) && !(sistNr != v.brukNr && v.leter == Bruk::Ingen && v.bruktT <= 0); sistNr = framme ? v.brukNr : -1;
		if (!i.bruk) { if ((nySti -= dt) <= 0 || si >= sti.size()) { v.Sti(s.x, s.y, mx, my, sti); si = 0; nySti = 1.5; } while (si < sti.size() && std::hypot(sti[si].first - s.x, sti[si].second - s.y) < 9) ++si; if (si < sti.size()) { i.dx = sti[si].first - s.x; i.dy = sti[si].second - s.y; } fast += dt; if (std::hypot(s.x - fx, s.y - fy) > 30) { fx = s.x; fy = s.y; fast = 0; } if (fast > 3) { i.dx = T(-1, 1); i.dy = T(-1, 1); if (fast > 3.5) { fast = 1; nySti = 0; if (++ant > 3 && mal >= 0 && !hjem) { hopp.push_back(mal); mal = -1; ant = 0; } } } }
		// kamp: skyt når den har fått reagert, gå til siden, og ta dekning når den er såret eller lader
		if (f) { if (tenk <= 0) { tenk = T(0.4, 1.1); side = T(0, 1) < 0.5 ? -1 : 1; } const double a = onsket; if (!hjem || fd < 200) { const double inn = fd > 260 ? 0.5 : fd < 110 ? -0.9 : 0; i.dx = -std::sin(a) * side + std::cos(a) * inn; i.dy = std::cos(a) * side + std::sin(a) * inn; } if (dyktig > 0.4) for (const Kule& u : v.kuler) if (!u.min && std::hypot(u.x - s.x, u.y - s.y) < 90 && T(0, 1) < dyktig * 0.04) i.rull = true; if (v.laderT > 0 && dyktig > 0.3) i.huk = true; const double ventet = 0.55 - 0.3 * dyktig; const double feil = std::abs(std::remainder(sikt - onsket, 2 * PI)); if (reak > ventet && feil < 0.12 && skudd <= 0) { i.trykk = i.skyt = true; skudd = s.vp == SMG ? 0 : Def(s.vp).takt + 0.12 * (1 - dyktig); } if (Def(s.vp).reserve > 0 && !v.reserve[s.vp] && !s.mag) i.velg = 0; }
		else { if (s.hp < 62 && v.bandasjer && v.bandasjeT <= 0) i.bandasje = true; if (s.mag < Def(s.vp).magasin / 2 && s.framme) i.lad = true; onsket = std::hypot(i.dx, i.dy) > 0.1 ? std::atan2(i.dy, i.dx) : sikt; if (v.alarm && i.bruk) onsket = sikt + 2 * dt; if (v.alarm && std::hypot(v.kjentx - s.x, v.kjenty - s.y) > 1e9) onsket = 0; for (size_t n = 1; n < v.p.size(); ++n) if (!v.alarm && v.p[n].slag == Folk::Sivil && v.p[n].vis > 0.5 && v.p[n].sinn != Sinn::Redd && v.k.SoneVed(mx, my - 14) && std::hypot(v.p[n].x - s.x, v.p[n].y - s.y) < 240) i.rop = true; }
		const double d = std::remainder(onsket - sikt, 2 * PI), snu = (5 + 7 * dyktig) * dt; sikt += std::clamp(d, -snu, snu) + (f ? T(-1, 1) * 0.012 * (1.4 - dyktig) : 0); i.sx = s.x + std::cos(sikt) * 200; i.sy = s.y - 26 + std::sin(sikt) * 200; return i;
	}
	int ant = 0, sistNr = -1;
};
