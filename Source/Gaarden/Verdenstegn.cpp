// Gården, folkene og dyrene. Alt som står på bakken tegnes i rekkefølge etter hvor føttene er
#include "Spill.h"
#include "Pensel.h"

using namespace gaard;
using namespace tegning;

namespace
{
struct FTing { double Y; const FFigur* F; FVector2D Sted; FStil Stil; int32 Folk = 0; };
constexpr int32 NABOX[4] = {0, 0, -1, 1}, NABOY[4] = {-1, 1, 0, 0}; const TCHAR NABO[4] = {'n', 's', 'v', 'o'};
}

bool AGaardSpill::Kan(FIntPoint F) const
{
	if (!G.Inne(F.X, F.Y)) return false; const gaard::Rute& Q = G.R(F.X, F.Y); if (G.Moden(Q)) return true; if (G.Vann(F.X, F.Y)) return G.vann < G.Kannerom();
	switch (static_cast<Valg>(Valgt))
	{
	case Valg::Hakke: return Q.ting == 's' || Q.ting == 't' || ((Q.ting == '.' || Q.ting == 'w') && !Q.jord);
	case Valg::Kanne: return Q.jord && Q.avling >= 0 && Q.fukt < FUKT * 0.8;
	case Valg::Ljaa: return Q.ting == 'w';
	case Valg::Spreder: return Q.ting == '.' && Q.avling < 0;
	default: return Q.jord && Q.avling < 0 && Q.ting == '.';
	}
}

void AGaardSpill::TegnJord()
{
	const FVector2D Halv = Vindu * 0.5 / Verdensskala(); const int32 X0 = FMath::Max(0, FMath::FloorToInt32((Kam.X - Halv.X) / R) - 1), X1 = FMath::Min(G.B - 1, FMath::CeilToInt32((Kam.X + Halv.X) / R) + 1), Y0 = FMath::Max(0, FMath::FloorToInt32((Kam.Y - Halv.Y) / R) - 1), Y1 = FMath::Min(G.H - 1, FMath::CeilToInt32((Kam.Y + Halv.Y) / R) + 1);
	const auto Jord = [this](int32 X, int32 Y) { return G.Inne(X, Y) && G.R(X, Y).jord; }; const auto Slag = [this](int32 X, int32 Y) { return G.R(X, Y).fukt > 0.0f ? TEXT('v') : TEXT('t'); };
	for (int32 Y = Y0; Y <= Y1; ++Y) for (int32 X = X0; X <= X1; ++X) if (Jord(X, Y))
	{
		const FVector2D S = FVector2D(X + 0.5, Y + 0.5) * R; const int32 N = X % 4 + 4 * (Y % 2); P->Figur(FString::Printf(TEXT("jord_%c%d"), Slag(X, Y), N), S);
		if (Slag(X, Y) == 't') for (int32 D = 0; D < 4; ++D) if (Jord(X + NABOX[D], Y + NABOY[D]) && Slag(X + NABOX[D], Y + NABOY[D]) == 'v') P->Figur(FString::Printf(TEXT("jordover_v%c%d"), NABO[D], N), S);
	}
	for (int32 Y = Y0; Y <= Y1; ++Y) for (int32 X = X0; X <= X1; ++X) if (Jord(X, Y)) for (int32 D = 0; D < 4; ++D) if (!Jord(X + NABOX[D], Y + NABOY[D])) P->Figur(FString::Printf(TEXT("jordkant_%c%c%d"), Slag(X, Y), NABO[D], D < 2 ? X % 4 : Y % 2), FVector2D(X + 0.5, Y + 0.5) * R);
}

void AGaardSpill::TegnFolk(const FString& Navn, FVector2D S, bool bB, bool bSp, double Gt, const TCHAR* Stilling)
{
	const int32 T = static_cast<int32>(Gt * 9.0) % 4; const TCHAR* Fot = Gt > 0.0 ? (T == 0 ? TEXT("_1") : T == 2 ? TEXT("_2") : TEXT("")) : TEXT(""); FStil St; St.bSpeil = bSp; St.Skala.Y = 1.0 + (Gt > 0.0 ? 0.018 * FMath::Abs(FMath::Sin(Gt * 14.0)) : 0.01 * FMath::Sin(Tid * 2.4 + S.X));
	P->Figur(Navn + (bB ? TEXT("_n") : TEXT("")) + (*Stilling ? Stilling : Fot), S * R, St);
}

void AGaardSpill::TegnSpiller()
{
	const FVector2D S(G.px, G.py + 0.1); const bool bSlag = Slagtid >= 0.0; const double T = bSlag ? Slagtid / SLAGTID : 0.0; const bool bBlunk = !bGaar && !bSlag && !bBak && FMath::Fmod(Tid, 3.7) > 3.58;
	const auto Redskap = [&]
	{
		if (!bSlag || Slagvalg < 0 || Slagvalg > 2) return; const double Side = bSpeil ? -1.0 : 1.0; const FVector2D Haand = S + FVector2D(Side * 0.55, bBak ? -1.25 : -1.05); FStil St; St.bSpeil = bSpeil;
		if (Slagvalg == 1) { St.Vinkel = Side * (10.0 + 28.0 * FMath::Sin(T * PI)); P->Figur(TEXT("r_kanne"), Haand * R, St); return; }
		St.Vinkel = Side * (Slagvalg == 0 ? FMath::Lerp(-55.0, 70.0, FMath::Square(T)) : FMath::Lerp(-70.0, 80.0, T)); P->Figur(VALGBILDE[Slagvalg], Haand * R, St);
	};
	if (bBak) Redskap(); TegnFolk(TEXT("spiller"), S, bBak, bSpeil, bGaar && !bSlag ? Gang + 0.01 : 0.0, bSlag ? TEXT("_f") : bBlunk ? TEXT("_b") : TEXT("")); if (!bBak) Redskap();
}

void AGaardSpill::TegnVerden()
{
	const double Sk = Verdensskala(); P->Kamera(Kam, Sk); P->Bakke(); TegnJord();
	const FVector2D Halv = Vindu * 0.5 / Sk / R, Midten = Kam / R; const FBox2D Syn(Midten - Halv - FVector2D(6.0, 2.0), Midten + Halv + FVector2D(6.0, 9.0));
	TArray<FTing> Ting; Ting.Reserve(900); const auto Legg = [&](const FFigur& F, double X, double Y, const FStil& S = FStil()) { if (Syn.IsInside(FVector2D(X, Y))) Ting.Add({Y, &F, FVector2D(X, Y), S}); }; const auto Navn = [&](const TCHAR* N, double X, double Y, const FStil& S = FStil()) { Legg(P->Finn(N), X, Y, S); };
	const auto Skygge = [&](double X, double Y, double St, float Dekning = 0.45f) { FStil S; S.Skala = FVector2D(St, St); S.Tone.A = Dekning; P->Figur(TEXT("skygge"), FVector2D(X, Y) * R, S); };
	const auto Jord = [this](int32 X, int32 Y) { return G.Inne(X, Y) && G.R(X, Y).jord; };
	// pynten: løse blomster forsvinner der det hakkes, og høye trær blir gjennomsiktige når spilleren står bak
	for (int32 N = 0; N < static_cast<int32>(G.pynt.size()); ++N)
	{
		const Gaard::Pynt& Q = G.pynt[N]; const int32 X = FMath::FloorToInt32(Q.x), Y = FMath::FloorToInt32(Q.y); if (!Syn.IsInside(FVector2D(Q.x, Q.y))) continue;
		if (Q.lost) { if (Jord(X, Y) || Jord(X - 1, Y) || Jord(X + 1, Y) || Jord(X, Y - 1) || Jord(X, Y + 1) || G.R(X, Y).ting != '.') continue; FStil S; S.Svai = FMath::Sin(Tid * 1.3 + Q.x * 0.8) * 0.9; Legg(*Pyntfigur[N], Q.x, Q.y, S); continue; }
		if (Q.navn.rfind("vannlilje", 0) == 0) { P->Figur(*Pyntfigur[N], FVector2D(Q.x, Q.y + FMath::Sin(Tid + Q.x) * 0.03) * R); continue; }
		FStil S; if (Q.navn.rfind("tre_", 0) == 0) { S.Svai = FMath::Sin(Tid * 0.8 + Q.x * 0.5) * 1.6; Skygge(Q.x, Q.y, 1.5); if (FMath::Abs(G.px - Q.x) < 1.9 && G.py < Q.y && G.py > Q.y - 5.6) S.Tone.A = 0.45f; }
		Legg(*Pyntfigur[N], Q.x, Q.y, S);
	}
	for (int32 Y = FMath::Max(0, FMath::FloorToInt32(Syn.Min.Y)); Y < FMath::Min(static_cast<double>(G.H), Syn.Max.Y); ++Y) for (int32 X = FMath::Max(0, FMath::FloorToInt32(Syn.Min.X)); X < FMath::Min(static_cast<double>(G.B), Syn.Max.X); ++X)
	{
		const gaard::Rute& Q = G.R(X, Y); const double* Ri = Rist.Find(FIntPoint(X, Y)); const double Dx = Ri ? FMath::Sin(*Ri * 60.0) * 0.06 * (1.0 - *Ri / 0.3) : 0.0;
		if (Q.ting == 'w') { FStil S; S.Svai = FMath::Sin(Tid * 1.6 + X * 0.7 + Y * 0.3) * 1.8; const double A = FMath::Abs(G.px - X - 0.5); if (A < 0.7 && FMath::Abs(G.py - Y - 0.5) < 0.6) S.Svai += (X + 0.5 > G.px ? 5.0 : -5.0) * (0.7 - A); Navn(*FString::Printf(TEXT("ugress%d"), (X * 7 + Y * 3) % 6), X + 0.5, Y + 0.95, S); }
		else if (Q.ting == 's') Navn(*FString::Printf(TEXT("elvestein%d"), (X + Y) % 3), X + 0.5 + Dx, Y + 0.8); else if (Q.ting == 't') Navn(TEXT("stubbe"), X + 0.5 + Dx, Y + 0.9);
		else if (Q.ting == 'S') Navn(*FString::Printf(TEXT("spreder%d"), static_cast<int32>(Tid * 9.0 + X) % 4), X + 0.5 + Dx, Y + 0.8);
		if (Q.avling >= 0) { const int32 St = G.Stadium(Q); FStil S; S.Svai = FMath::Sin(Tid * 1.4 + X * 0.9) * (St > 3 ? 0.9 : 0.4); if (FMath::Abs(G.px - X - 0.5) < 0.5 && FMath::Abs(G.py - Y - 0.6) < 0.45) S.Skala.Y = 0.93; Navn(*FString::Printf(TEXT("%s%d_%d"), PLANTE[Q.avling], St, (X * 3 + Y * 5) % 3), X + 0.5, Y + 0.8, S); }
	}
	const double Hx = G.dorX - 1.06, Hy = G.dorY - 0.35; Navn(TEXT("hus"), Hx, Hy); Navn(TEXT("bronn"), G.bronnX, G.bronnY); Navn(TEXT("plass_bod"), G.bodX, G.bodY); int32 Ikasse = 0; for (const int N : G.kasse) Ikasse += N; Navn(Ikasse ? TEXT("kasse_full") : TEXT("kasse"), G.kasseX, G.kasseY);
	Navn(G.honsehus ? TEXT("honsehus") : TEXT("honsehus_ruin"), G.honsX, G.honsY); if (G.honsehus) Navn(G.trau > 12 ? TEXT("trau2") : G.trau > 0 ? TEXT("trau1") : TEXT("trau0"), G.trauX, G.trauY); Navn(TEXT("katt_rod_l"), 16.4, 11.9);
	const auto Gjerde = [this](int32 X, int32 Y) { return X >= G.gx0 && X <= G.gx1 && Y >= G.gy0 && Y <= G.gy1 && (X == G.gx0 || X == G.gx1 || Y == G.gy0 || Y == G.gy1); }; static const TCHAR* const SIDE[4] = {TEXT("gjerde_nord"), TEXT("gjerde_sor"), TEXT("gjerde_vest"), TEXT("gjerde_ost")};
	for (int32 Y = G.gy0; Y <= G.gy1; ++Y) for (int32 X = G.gx0; X <= G.gx1; ++X) { if (!Gjerde(X, Y)) continue; if (X == G.grindX && Y == G.gy0) { Navn(TEXT("gjerde_grind_aapen"), X + 0.5, Y + 1.0); continue; } for (int32 D = 0; D < 4; ++D) if (Gjerde(X + NABOX[D], Y + NABOY[D])) Navn(SIDE[D], X + 0.5, Y + 1.0); Navn(TEXT("gjerde_stolpe"), X + 0.5, Y + 1.001); }
	for (const Egg& E : G.egg) { Skygge(E.x, E.y, 0.3); Navn(TEXT("i_egg"), E.x, E.y); }
	const bool bNatt = G.tid > 20.5;
	for (int32 N = 0; N < static_cast<int32>(G.hons.size()); ++N)
	{
		const Hone& H = G.hons[N]; Skygge(H.x, H.y, 0.42); FStil S; S.bSpeil = H.venstre; const double F = Tid + N * 1.7; const FString B = FString(HONEBILDE[H.farge]) + (H.gaar ? (static_cast<int32>(F * 8.0) % 2 ? TEXT("_1") : TEXT("_2")) : bNatt ? TEXT("_l") : FMath::Fmod(F, 3.1) < 1.1 ? TEXT("_b") : TEXT("")); Navn(*B, H.x, H.y, S);
	}
	// folkene får en plass i rekken og tegnes når turen kommer
	const double Mx = G.bodX + 2.8, My = G.bodY + 0.25; Skygge(Mx, My, 0.65); Ting.Add({My, nullptr, FVector2D(Mx, My), FStil(), 1}); Skygge(G.px, G.py + 0.1, 0.65); Ting.Add({G.py + 0.1, nullptr, FVector2D(G.px, G.py + 0.1), FStil(), 2});
	const Hjelper& W = G.hjelper; if (W.ansatt) { Skygge(W.x, W.y, 0.65); Ting.Add({W.y, nullptr, FVector2D(W.x, W.y), FStil(), 3}); }
	Ting.StableSort([](const FTing& A, const FTing& B) { return A.Y < B.Y; });
	for (const FTing& T : Ting)
	{
		if (T.F) P->Figur(*T.F, T.Sted * R, T.Stil); else if (T.Folk == 2) TegnSpiller();
		else if (T.Folk == 1) TegnFolk(TEXT("marlow"), T.Sted, false, G.px < T.Sted.X, 0.0, FMath::Fmod(Tid, 4.3) > 4.18 ? TEXT("_b") : TEXT(""));
		else { const bool bB = W.blikk < 0.0 && W.gaar; TegnFolk(TEXT("wren"), T.Sted, bB, W.venstre, W.gaar ? Tid : 0.0, W.gaar ? TEXT("") : W.prat > 0.0 ? (static_cast<int32>(Tid * 7.0) % 2 ? TEXT("_m") : TEXT("")) : W.arbeid > 0.0 ? TEXT("_f") : FMath::Fmod(Tid + 1.9, 3.9) > 3.78 ? TEXT("_b") : TEXT("")); if (W.arbeid > 0.0 && W.jobb == Jobb::Vanne) { FStil S; S.bSpeil = W.venstre; S.Vinkel = (W.venstre ? -1.0 : 1.0) * 24.0; P->Figur(TEXT("r_kanne"), (T.Sted + FVector2D(W.venstre ? -0.55 : 0.55, -1.0)) * R, S); } }
	}
	TegnFx(); TegnLys(); TegnMerke();
}

void AGaardSpill::TegnFx()
{
	for (const FFx& E : Effekter)
	{
		if (E.Alder < 0.0) continue; const double T = E.Alder / E.Liv; FStil S; S.Tone = E.Tone; const FVector2D Q = E.Sted * R;
		switch (E.Art)
		{
		case EFx::Flis: S.Tone.A *= static_cast<float>(1.0 - T * T); S.Vinkel = T * 300.0 + E.Fart.X * 40.0; P->Figur(E.Bilde.IsEmpty() ? FString(TEXT("flis")) : E.Bilde, Q, S); break;
		case EFx::Draape: S.Tone.A *= static_cast<float>(1.0 - T * T * T); P->Figur(TEXT("prikk"), Q, S); break;
		case EFx::Roeyk: S.Tone.A *= static_cast<float>(FMath::Min(1.0, T * 6.0) * (1.0 - T)); S.Skala = FVector2D(1.0, 1.0) * (0.9 + T * 1.2); P->Figur(TEXT("poff"), Q, S); break;
		case EFx::Gnist: S.Tone.A *= static_cast<float>(FMath::Sin(T * PI)); P->Figur(TEXT("prikk"), Q, S); break;
		case EFx::Fly: { const FVector2D V = FMath::Lerp(E.Sted, E.Til, T * T) - FVector2D(0.0, FMath::Sin(T * PI) * 0.8); P->Ikon(E.Bilde, V * R, 26.0); break; }
		case EFx::Merke: S.Tone.A *= static_cast<float>(1.0 - FMath::Max(0.0, T - 0.7) / 0.3); P->Figur(E.Bilde, Q, S); break;
		default: break; // teksten tegnes med flaten, så den er like stor på alle avstander
		}
	}
}

// Skumring og natt legger seg over alt, og vinduene og lykta lyser opp
void AGaardSpill::TegnLys()
{
	const double Kveld = FMath::SmoothStep(16.5, 19.0, G.tid) * (1.0 - FMath::SmoothStep(19.0, 21.0, G.tid)), Natt = FMath::SmoothStep(18.5, 21.5, G.tid), Gry = 1.0 - FMath::SmoothStep(6.0, 7.5, G.tid); const FVector2D Str = Vindu / Verdensskala() + FVector2D(8.0, 8.0), H = Kam - Str * 0.5;
	if (Kveld > 0.0) P->Flate(H, Str, UPensel::Farge(0xff8a3c, static_cast<float>(Kveld * 0.16))); if (Gry > 0.0) P->Flate(H, Str, UPensel::Farge(0xffc890, static_cast<float>(Gry * 0.14))); if (Natt <= 0.0) return; P->Flate(H, Str, UPensel::Farge(0x0c1550, static_cast<float>(Natt * 0.5)));
	const auto Lys = [&](double X, double Y, double St, float A) { FStil S; S.Skala = FVector2D(St, St); S.Tone = UPensel::Farge(0xffd890, static_cast<float>(Natt) * A * static_cast<float>(1.0 + 0.04 * FMath::Sin(Tid * 5.0 + X))); P->Figur(TEXT("glod"), FVector2D(X, Y) * R, S); };
	Lys(18.3, G.bronnY - 1.6, 1.7, 0.9f); Lys(G.dorX, G.dorY - 2.6, 1.1, 0.8f); Lys(G.dorX - 3.35, G.dorY - 2.0, 1.4, 0.85f); Lys(G.dorX + 2.3, G.dorY - 2.0, 1.2, 0.8f); Lys(G.bodX, G.bodY - 1.8, 1.7, 0.6f); if (G.honsehus) Lys(G.honsX - 0.2, G.honsY - 1.6, 1.2, 0.6f);
}

// ruten redskapet treffer
void AGaardSpill::TegnMerke()
{
	if (Pause_() || OverFlaten()) return; int32 Nr; if (Under(Nr) != ENaer::Ingen) return; const FIntPoint F = Rute(); if (!Kan(F)) return; const bool bVann = G.Vann(F.X, F.Y), bNaer = G.Naar(F.X + 0.5, F.Y + 0.5, bVann ? 3.0 : REKKE);
	if (static_cast<Valg>(Valgt) == Valg::Spreder && !bVann && !G.Moden(G.R(F.X, F.Y))) P->Flate(FVector2D(F.X - 2, F.Y - 2) * R, FVector2D(5.0, 5.0) * R, UPensel::Farge(0x7cd4f4, 0.22f));
	FStil S; S.Tone = UPensel::Farge(bNaer ? KREM : MORKT, bNaer ? 0.95f : 0.45f); P->Figur(TEXT("ramme"), FVector2D(F.X + 0.5, F.Y + 0.5) * R, S);
}
