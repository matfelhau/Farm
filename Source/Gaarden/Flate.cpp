// Panelene rundt spillet. Skjermen er alltid 540 enheter høy
#include "Spill.h"
#include "Lyd.h"
#include "Pensel.h"

using namespace gaard;
using namespace tegning;

namespace
{
FLinearColor F(uint32 C, float A = 1.0f) { return UPensel::Farge(C, A); }
FString Klokke(double T) { const int32 M = FMath::FloorToInt32(T * 6.0) * 10; return FString::Printf(TEXT("%d:%02d"), M / 60 % 24, M % 60); }
constexpr double BUNN = 540.0;
}

void AGaardSpill::Flate(FVector2D S, FVector2D M, float Dekning) { P->Panel(S, M, F(MORKT, Dekning)); Flater.Add(FBox2D(S, S + M)); }
void AGaardSpill::Stolpe(FVector2D S, double B, double Del, const FLinearColor& Tone) { P->Flate(S, FVector2D(B, 4.0), F(DELE)); if (Del > 0.0) P->Flate(S, FVector2D(B * FMath::Clamp(Del, 0.0, 1.0), 4.0), Tone); }
bool AGaardSpill::Boks(FVector2D S, FVector2D M, EKnapp Hva, int32 Nr, bool bPaa, bool bValgt)
{
	const FVector2D Q = Mus / U(); const bool bOver = Q.X >= S.X && Q.Y >= S.Y && Q.X < S.X + M.X && Q.Y < S.Y + M.Y; Knapper.Add({S, M, Hva, Nr, bPaa});
	P->Panel(S, M, bValgt ? F(GULL) : bOver && bPaa ? F(OVER) : bPaa ? F(PANEL, 0.97f) : F(0x1f2b4d, 0.92f), 2.0); return bOver;
}

void AGaardSpill::TegnFlaten()
{
	const double S = U(); Bredden = Vindu.X / S; P->Kamera(Vindu * 0.5 / S, S);
	// ordene som svever over gården
	for (const FFx& E : Effekter) if (E.Art == EFx::Tekst && E.Alder >= 0.0) { const double T = E.Alder / E.Liv; const float A = static_cast<float>(1.0 - FMath::Max(0.0, T - 0.65) / 0.35); const FVector2D Q = Skjerm(E.Sted); FLinearColor C = E.Tone; C.A *= A; P->Tekst(E.Ord, Q + FVector2D(E.Bilde.IsEmpty() ? 0.0 : 9.0, 0.0), C, 1.0, 0.5); if (!E.Bilde.IsEmpty()) P->Ikon(E.Bilde, Q + FVector2D(-P->Bredde(E.Ord) * 0.5 - 4.0, 4.0), 16.0, FLinearColor(1, 1, 1, A)); }
	if (const Hjelper& W = G.hjelper; W.ansatt && W.prat > 0.0 && Sovtid < 0.0) { const FString O = UTF8_TO_TCHAR(PRAT[W.ord]); const FVector2D Q = Skjerm(FVector2D(W.x, W.y - 2.35)); const double B = P->Bredde(O) + 14.0; P->Panel(Q - FVector2D(B * 0.5, 18.0), FVector2D(B, 19.0), F(KREM), 2.0); P->Tekst(O, Q - FVector2D(0.0, 13.0), F(MORKT), 1.0, 0.5, false); }
	if (!Pause_())
	{
		int32 Nr; const ENaer H = Naermest(Nr); FVector2D Q; const TCHAR* Ord = nullptr;
		switch (H) { case ENaer::Butikk: Ord = TEXT("Shop"); Q = FVector2D(G.bodX, G.bodY - 4.1); break; case ENaer::Dor: if (G.KanSove()) Ord = TEXT("Sleep"); Q = FVector2D(G.dorX, G.dorY - 3.6); break; case ENaer::Trau: Ord = TEXT("Feed"); Q = FVector2D(G.trauX, G.trauY - 1.5); break; case ENaer::Hone: Ord = TEXT("Pet"); Q = FVector2D(G.hons[Nr].x, G.hons[Nr].y - 1.6); break; case ENaer::Hjelper: if (G.hjelper.prat <= 0.0) Ord = TEXT("Wren"); Q = FVector2D(G.hjelper.x, G.hjelper.y - 2.7); break; default: break; }
		if (Ord) { const FVector2D M = Skjerm(Q); const double B = P->Bredde(Ord) + 32.0; const FVector2D Hj(M.X - B * 0.5, FMath::Max(4.0, M.Y - 10.0)); P->Panel(Hj, FVector2D(B, 20.0), F(MORKT, 0.94f), 2.0); P->Panel(Hj + FVector2D(4.0, 3.0), FVector2D(15.0, 14.0), F(GULL), 0.0); P->Tekst(TEXT("E"), Hj + FVector2D(11.5, 5.5), F(MORKT), 1.0, 0.5, false); P->Tekst(Ord, Hj + FVector2D(25.0, 5.5), F(KREM)); }
		// innholdet i kassen når spilleren står ved den
		if (G.Naar(G.kasseX, G.kasseY, 2.2)) { TArray<int32> I; for (int32 V = 0; V < VARER; ++V) if (G.kasse[V]) I.Add(V); if (I.Num()) { const FVector2D M = Skjerm(FVector2D(G.kasseX, G.kasseY - 2.3)); const double B = I.Num() * 44.0 + 8.0; P->Panel(M - FVector2D(B * 0.5, 0.0), FVector2D(B, 26.0), F(MORKT, 0.94f), 2.0); for (int32 N = 0; N < I.Num(); ++N) { P->Ikon(VAREBILDE[I[N]], M + FVector2D(-B * 0.5 + 16.0 + N * 44.0, 13.0), 18.0); P->Tekst(FString::FromInt(G.kasse[I[N]]), M + FVector2D(-B * 0.5 + 28.0 + N * 44.0, 8.0), F(KREM)); } } }
	}
	if (Sovtid < 0.0 && Panelet != EPanel::Butikk) { TegnMaal(); TegnSekk(); TegnRad(); } if (Sovtid < 0.0) TegnKlokke();
	if (Sovtid >= 0.0) { const double A = Sovtid < 0.9 ? Sovtid / 0.9 : Panelet == EPanel::Dag ? 1.0 : 1.0 - (Sovtid - 1.4) / (SOVETID - 1.4); P->Flate(FVector2D::ZeroVector, FVector2D(Bredden + 2.0, BUNN * 1.5), F(0x0a0c20, static_cast<float>(FMath::Clamp(A, 0.0, 1.0)))); }
	switch (Panelet) { case EPanel::Butikk: TegnButikk(); break; case EPanel::Hjelper: TegnHjelper(); break; case EPanel::Dag: TegnDag(); break; case EPanel::Meny: case EPanel::Spor: TegnMeny(); break; default: break; }
	TegnFanfare();
}

// ------------------------------------------------ det neste målet
void AGaardSpill::TegnMaal()
{
	const int32 N = G.Nivaa(); if (N >= NIVAAER) { Flate({12, 12}, {196, 42}); P->Tekst(UTF8_TO_TCHAR(Nivaaet(NIVAAER).navn), {22, 19}, F(GULL)); P->Tekst(Tall(G.tjent) + TEXT(" earned"), {22, 35}, F(KREM)); return; }
	const Nivaadata& Q = Nivaaet(N + 1); const double B = FMath::Max(196.0, P->Bredde(UTF8_TO_TCHAR(Q.navn)) + 66.0); Flate({12, 12}, {B, 58}); const FVector2D I(33, 40); P->Ikon(KJOPBILDE[static_cast<int32>(Q.bilde)], I, 34.0, N + 1 == NIVAAER ? FLinearColor(1.0f, 0.85f, 0.4f) : FLinearColor::White);
	P->Tekst(UTF8_TO_TCHAR(Q.navn), {56, 19}, F(GULL)); P->Tekst(FString::Printf(TEXT("%s of %s earned"), *Tall(G.tjent), *Tall(Q.krav)), {56, 36}, F(KREM)); const int32 Fra = Nivaaet(N).krav; Stolpe({56, 54}, B - 56.0, static_cast<double>(G.tjent - Fra) / (Q.krav - Fra), F(GULL));
}

void AGaardSpill::TegnKlokke()
{
	const double X = Bredden - 146.0; Flate({X, 12}, {134, 58}); const double Hopp = Pengerist < 0.3 ? FMath::Sin(Pengerist / 0.3 * PI) * 3.0 : 0.0; P->Ikon(TEXT("mynt"), {X + 18, 30 - Hopp}, 18.0); P->Tekst(Tall(FMath::RoundToInt32(Pengevis)), {X + 32, 23 - Hopp}, F(GULL), 2.0);
	const bool bKveld = G.KanSove(); P->Tekst(FString::Printf(TEXT("Day %d"), G.dag), {X + 10, 52}, F(KREM)); P->Ikon(bKveld ? TEXT("maane") : TEXT("sol"), {X + 78, 56}, 18.0); P->Tekst(Klokke(G.tid), {X + 124, 52}, F(G.tid > 22.0 ? DAARLIG : KREM), 1.0, 1.0);
}

void AGaardSpill::TegnSekk()
{
	TArray<TPair<FString, int32>> I; for (int32 V = 0; V < VARER; ++V) if (G.sekk[V]) I.Add({VAREBILDE[V], G.sekk[V]}); if (G.hoy) I.Add({TEXT("i_hoy"), G.hoy}); if (I.IsEmpty()) return;
	const int32 Rad = 3; const double B = FMath::Min(I.Num(), Rad) * 50.0 + 10.0; const int32 Rader = (I.Num() + Rad - 1) / Rad; const double H = Rader * 28.0 + 6.0, Y = BUNN - 12.0 - H; Flate({12, Y}, {B, H});
	for (int32 N = 0; N < I.Num(); ++N) { const FVector2D S(30.0 + N % Rad * 50.0, Y + 17.0 + N / Rad * 28.0); P->Ikon(I[N].Key, S, 22.0); P->Tekst(FString::FromInt(I[N].Value), S + FVector2D(14.0, -4.0), F(KREM)); }
}

// ------------------------------------------------ redskapene
void AGaardSpill::TegnRad()
{
	const double Hele = VALGENE * 48.0 - 4.0, X0 = FMath::Max(178.0, (Bredden - Hele) * 0.5), Y = BUNN - 58.0;
	for (int32 I = 0; I < VALGENE; ++I)
	{
		const FVector2D H(X0 + I * 48.0, Y); const bool bV = I == Valgt, bFro = I >= 3 && I < 6; const int32 N = bFro ? G.fro[I - 3] : I == 6 ? G.spredere : 1; const bool bOver = Boks(H, {44, 46}, EKnapp::Valg, I, true, bV); FLinearColor T = I == 1 && G.gullkanne ? FLinearColor(1.0f, 0.82f, 0.35f) : FLinearColor::White; if (!N) T.A = 0.35f;
		P->Ikon(VALGBILDE[I], H + FVector2D(22.0, 24.0), 32.0, T); P->Tekst(FString::FromInt(I + 1), H + FVector2D(5.0, 4.0), F(bV ? MORKT : SVAK), 1.0, 0.0, !bV); if (I >= 3 && N) P->Tekst(FString::FromInt(N), H + FVector2D(40.0, 34.0), F(KREM), 1.0, 1.0);
		if (I == 1) { P->Flate(H + FVector2D(5.0, 39.0), {34, 3}, F(MORKT)); P->Flate(H + FVector2D(5.0, 39.0), {34.0 * G.vann / G.Kannerom(), 3}, F(G.vann ? 0x4cc4f0 : ROEDT)); }
		if (bOver) { const double B = P->Bredde(VALGNAVN[I]) + 16.0; P->Panel(H + FVector2D(22.0 - B * 0.5, -26.0), {B, 20}, F(MORKT, 0.96f), 2.0); P->Tekst(VALGNAVN[I], H + FVector2D(22.0, -20.5), F(KREM), 1.0, 0.5); }
	}
}

// ------------------------------------------------ butikken
void AGaardSpill::TegnButikk()
{
	const FVector2D M(700, 388), H((Bredden - M.X) * 0.5, 78.0); Flate(H, M, 0.96f); P->Ikon(TEXT("marlow"), H + FVector2D(36.0, 34.0), 62.0); P->Tekst(TEXT("Marlow's stall"), H + FVector2D(66.0, 20.0), F(GULL), 2.0); Boks(H + FVector2D(M.X - 34.0, 12.0), {22, 20}, EKnapp::Lukk, 0); P->Tekst(TEXT("x"), H + FVector2D(M.X - 23.0, 17.0), F(KREM), 1.0, 0.5);
	// det spilleren har å selge
	double Y = H.Y + 74.0; const double X = H.X + 16.0; bool bNoe = false;
	for (int32 V = 0; V < VARER; ++V)
	{
		const int32 N = G.sekk[V] + G.kasse[V]; bNoe |= N > 0; const FVector2D S(X, Y + V * 52.0); Boks(S, {200, 46}, EKnapp::Selg, V, N > 0); P->Ikon(VAREBILDE[V], S + FVector2D(24.0, 23.0), 32.0, FLinearColor(1, 1, 1, N ? 1.0f : 0.35f)); P->Tekst(VARENAVN[V], S + FVector2D(48.0, 9.0), F(N ? KREM : SVAK, N ? 1.0f : 0.6f)); P->Tekst(FString::Printf(TEXT("%d x %d"), N, Pris(V)), S + FVector2D(48.0, 26.0), F(SVAK, N ? 1.0f : 0.6f)); if (N) { const FString T = FString::Printf(TEXT("+%d"), N * Pris(V)); P->Tekst(T, S + FVector2D(190.0, 17.0), F(GULL), 1.0, 1.0); }
	}
	const FVector2D A(X, H.Y + M.Y - 60.0); Boks(A, {200, 44}, EKnapp::SelgAlt, 0, bNoe, bNoe); P->Tekst(TEXT("Sell all"), A + FVector2D(14.0, 17.0), F(bNoe ? MORKT : SVAK), 1.0, 0.0, !bNoe); if (bNoe) P->Tekst(FString::Printf(TEXT("+%s"), *Tall(G.Verdi())), A + FVector2D(188.0, 13.0), F(MORKT), 2.0, 1.0, false);
	// det som kan kjøpes
	const double Xk = X + 216.0, Bk = M.X - 248.0; Y = H.Y + 52.0;
	for (int32 I = 0; I < KJOPENE; ++I)
	{
		const Kjop K = static_cast<Kjop>(I); const Kjopsdata& D = Kjopet(K); const bool bApen = G.Nivaa() >= D.nivaa, bEid = G.Kjopt(K), bFro = K == Kjop::FroGulrot || K == Kjop::FroPotet || K == Kjop::FroKaal, bKan = G.KanKjope(K); const FVector2D S(Xk, Y + I * 32.6); P->Panel(S, {Bk, 30}, F(0x1f2b4d, 0.9f), 0.0);
		P->Ikon(bApen ? KJOPBILDE[I] : TEXT("laas"), S + FVector2D(18.0, 15.0), bApen ? 26.0 : 18.0, K == Kjop::Gullkanne && bApen ? FLinearColor(1.0f, 0.82f, 0.35f) : FLinearColor::White); FString Navn = UTF8_TO_TCHAR(D.navn); if (K == Kjop::Hone && G.honsehus) Navn += FString::Printf(TEXT("  %d of %d"), static_cast<int32>(G.hons.size()), G.Maks(K));
		P->Tekst(Navn, S + FVector2D(38.0, 4.0), F(bApen ? KREM : SVAK)); P->Tekst(!bApen ? FString::Printf(TEXT("Earn %s in total"), *Tall(Nivaaet(D.nivaa).krav)) : K == Kjop::Hone && !G.honsehus ? FString(TEXT("Needs a henhouse")) : FString(UTF8_TO_TCHAR(D.om)), S + FVector2D(38.0, 17.0), F(SVAK, 0.9f)); if (!bApen) continue;
		if (bEid) { P->Tekst(TEXT("Yours"), S + FVector2D(Bk - 12.0, 10.0), F(GOD), 1.0, 1.0); continue; }
		const auto Kjopsknapp = [&](double Kx, double B, int32 Nr, int32 Pr, const FString& For, bool bPaa) { const FVector2D Q = S + FVector2D(Kx, 3.0); Boks(Q, {B, 24}, EKnapp::Kjop, Nr, bPaa); P->Tekst(For, Q + FVector2D(7.0, 7.5), F(SVAK)); P->Ikon(TEXT("mynt"), Q + FVector2D(B - 13.0, 12.0), 14.0); P->Tekst(Tall(Pr), Q + FVector2D(B - 23.0, 7.5), F(bPaa ? GULL : DAARLIG), 1.0, 1.0); };
		if (bFro) { Kjopsknapp(Bk - 150.0, 62.0, I, D.pris, TEXT("1"), bKan); Kjopsknapp(Bk - 82.0, 76.0, I + 100, D.pris * 5, TEXT("5"), bKan && G.penger >= D.pris * 5); } else Kjopsknapp(Bk - 82.0, 76.0, I, D.pris, FString(), bKan);
	}
}

void AGaardSpill::TegnHjelper()
{
	const FVector2D M(330, 176), H((Bredden - M.X) * 0.5, 170.0); Flate(H, M, 0.96f); P->Figur(FMath::Fmod(Tid, 3.9) > 3.78 ? TEXT("wren_b") : TEXT("wren"), H + FVector2D(44.0, 88.0)); P->Tekst(TEXT("Wren"), H + FVector2D(84.0, 18.0), F(GULL), 2.0); P->Tekst(G.hjelper.betalt ? TEXT("30 a day, paid every morning") : TEXT("Not paid today, so not working"), H + FVector2D(84.0, 46.0), F(G.hjelper.betalt ? SVAK : DAARLIG)); P->Tekst(TEXT("Hums to the plants"), H + FVector2D(84.0, 62.0), F(SVAK));
	static const TCHAR* const NAVN[3] = {TEXT("Rest"), TEXT("Water"), TEXT("Harvest")}; static const TCHAR* const BILDE[3] = {TEXT("b_sov"), TEXT("r_kanne"), TEXT("r_kurv")}; static const int32 REKKE_[3] = {1, 2, 0};
	for (int32 I = 0; I < 3; ++I) { const int32 J = REKKE_[I]; const FVector2D S = H + FVector2D(14.0 + I * 102.0, 102.0); const bool bV = static_cast<int32>(G.hjelper.jobb) == J; Boks(S, {98, 60}, EKnapp::Jobb, J, true, bV); P->Ikon(BILDE[J], S + FVector2D(49.0, 23.0), 30.0); P->Tekst(NAVN[J], S + FVector2D(49.0, 43.0), F(bV ? MORKT : KREM), 1.0, 0.5, !bV); }
}

void AGaardSpill::TegnDag()
{
	const Dagsslutt& D = G.sist; int32 Rader = 0; for (const int N : D.solgt) Rader += N > 0; const double Hh = 150.0 + FMath::Max(1, Rader) * 28.0 + (D.lonn ? 24.0 : 0.0); const FVector2D M(300, Hh), H((Bredden - M.X) * 0.5, (BUNN - Hh) * 0.5); Flate(H, M, 1.0f); P->Ikon(TEXT("maane"), H + FVector2D(26.0, 28.0), 22.0); P->Tekst(FString::Printf(TEXT("Day %d"), D.dag), H + FVector2D(46.0, 20.0), F(GULL), 2.0); double Y = H.Y + 58.0;
	for (int32 V = 0; V < VARER; ++V) if (D.solgt[V]) { P->Ikon(VAREBILDE[V], {H.X + 28, Y + 6}, 22.0); P->Tekst(FString::Printf(TEXT("%d %s"), D.solgt[V], *FString(VARENAVN[V]).ToLower()), {H.X + 48, Y}, F(KREM)); P->Tekst(FString::Printf(TEXT("+%s"), *Tall(D.solgt[V] * Pris(V))), {H.X + 282, Y}, F(GULL), 1.0, 1.0); Y += 28.0; }
	if (!Rader) { P->Tekst(TEXT("Nothing sold today"), {H.X + 20, Y}, F(SVAK)); Y += 28.0; } if (D.lonn) { P->Tekst(TEXT("Wren's pay"), {H.X + 48, Y}, F(KREM)); P->Tekst(FString::Printf(TEXT("-%d"), D.lonn), {H.X + 282, Y}, F(DAARLIG), 1.0, 1.0); Y += 24.0; }
	P->Flate({H.X + 18, Y}, {264, 1}, F(DELE)); P->Tekst(TEXT("Earned"), {H.X + 20, Y + 12}, F(KREM)); P->Tekst(Tall(D.tjent), {H.X + 282, Y + 8}, F(GULL), 2.0, 1.0); const FVector2D S(H.X + 18, H.Y + Hh - 46.0); Boks(S, {264, 32}, EKnapp::Morgen, 0, true, true); P->Tekst(FString::Printf(TEXT("Start day %d"), G.dag), S + FVector2D(132.0, 11.0), F(MORKT), 1.0, 0.5, false);
}

void AGaardSpill::TegnMeny()
{
	P->Flate(FVector2D::ZeroVector, FVector2D(Bredden + 2.0, BUNN * 1.5), F(0x0a0c20, 0.45f)); const bool bSpor = Panelet == EPanel::Spor; const FVector2D M(260, bSpor ? 160 : 248), H((Bredden - M.X) * 0.5, 130.0); Flate(H, M, 0.97f); int32 N = 0; const auto Rad = [&](const FString& Ord, EKnapp K, bool bGull = false) { const FVector2D S = H + FVector2D(16.0, 50.0 + N++ * 38.0 + (bSpor ? 16.0 : 0.0)); Boks(S, {228, 32}, K, 0, true, bGull); P->Tekst(Ord, S + FVector2D(114.0, 11.0), F(bGull ? MORKT : KREM), 1.0, 0.5, !bGull); };
	P->Tekst(bSpor ? TEXT("Start over?") : TEXT("Paused"), H + FVector2D(130.0, 16.0), F(GULL), 2.0, 0.5);
	if (bSpor) { P->Tekst(TEXT("This farm is put aside"), H + FVector2D(130.0, 44.0), F(SVAK), 1.0, 0.5); Rad(TEXT("Keep this farm"), EKnapp::Tilbake, true); Rad(TEXT("Start a new farm"), EKnapp::NyJa); return; }
	Rad(TEXT("Continue"), EKnapp::Fortsett, true); Rad(Lyd->bStille ? TEXT("Sound: off") : TEXT("Sound: on"), EKnapp::Lyd); Rad(TEXT("Fullscreen or window"), EKnapp::Skjerm); Rad(TEXT("New farm"), EKnapp::NyGaard); Rad(TEXT("Save and quit"), EKnapp::Avslutt);
}

void AGaardSpill::TegnFanfare()
{
	if (Fanfare < 0.0 || Panelet == EPanel::Dag || Panelet == EPanel::Meny || Panelet == EPanel::Spor || Sovtid >= 0.0) return; const Nivaadata& Q = Nivaaet(Fanfareniva); const FString O = UTF8_TO_TCHAR(Q.navn); const double B = FMath::Max(180.0, P->Bredde(O, 2.0) + 76.0), Inn = FMath::SmoothStep(0.0, 0.25, Fanfare) * (1.0 - FMath::SmoothStep(4.1, 4.5, Fanfare)), Y = FMath::Lerp(-60.0, 12.0, Panelet == EPanel::Butikk ? 1.0 : Inn);
	const FVector2D H((Bredden - B) * 0.5, Y); P->Panel(H, {B, 54}, F(GULL)); P->Ikon(KJOPBILDE[static_cast<int32>(Q.bilde)], H + FVector2D(32.0, 27.0), 40.0, Fanfareniva >= 8 ? FLinearColor(1.0f, 0.82f, 0.35f) : FLinearColor::White); P->Tekst(Fanfareniva == NIVAAER ? TEXT("You made it") : TEXT("New at Marlow's"), H + FVector2D(60.0, 9.0), F(MORKT), 1.0, 0.0, false); P->Tekst(O, H + FVector2D(60.0, 24.0), F(MORKT), 2.0, 0.0, false);
}
