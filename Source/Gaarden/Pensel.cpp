#include "Pensel.h"

#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"

namespace
{
constexpr int32 Arkskala = 3, Bakkeskala = 2;

// Hver piksel blir til Ganger x Ganger og jevnes ut først når den vises. Da er pikslene like store i alle størrelser
UTexture2D* LesBilde(const TCHAR* Navn, FSlateBrush& Pensel, int32 Ganger)
{
	FImage B; UTexture2D* T = nullptr;
	if (FImageUtils::LoadImage(*(FPaths::ProjectContentDir() / TEXT("Bilder") / Navn), B))
	{
		B.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB); const TArrayView64<FColor> F = B.AsBGRA8(); const int32 X = B.SizeX, Y = B.SizeY; TArray<FColor> K(F.GetData(), X * Y);
		// gjennomsiktige piksler låner farge av naboen, så kantene ikke får en mørk rand
		for (int32 J = 1; J < Y - 1; ++J) for (int32 I = 1; I < X - 1; ++I) if (F[J * X + I].A == 0) for (const int32 N : {-1, 1, -X, X}) if (const FColor& Q = F[J * X + I + N]; Q.A) { K[J * X + I] = FColor(Q.R, Q.G, Q.B, 0); break; }
		T = UTexture2D::CreateTransient(X * Ganger, Y * Ganger, PF_B8G8R8A8);
		if (T)
		{
			FTexture2DMipMap& M = T->GetPlatformData()->Mips[0]; FColor* Ut = static_cast<FColor*>(M.BulkData.Lock(LOCK_READ_WRITE));
			ParallelFor(Y * Ganger, [&](int32 J) { for (int32 I = 0; I < X * Ganger; ++I) Ut[static_cast<int64>(J) * X * Ganger + I] = K[J / Ganger * X + I / Ganger]; });
			M.BulkData.Unlock(); T->SRGB = true;
		}
	}
	if (!T) { UE_LOG(LogTemp, Error, TEXT("MANGLER BILDE %s"), Navn); return nullptr; }
	T->Filter = TF_Bilinear; T->AddressX = T->AddressY = TA_Clamp; T->GetPlatformData()->Mips[0].BulkData.SetBulkDataFlags(BULKDATA_SingleUse); T->UpdateResource();
	Pensel.SetResourceObject(T); Pensel.DrawAs = ESlateBrushDrawType::Image; Pensel.ImageSize = FVector2D(T->GetSizeX(), T->GetSizeY());
	return T;
}
}

bool UPensel::Start()
{
	Arkbilde = LesBilde(TEXT("ark.png"), Ark, Arkskala); if (Arkbilde) Arkmaal = FVector2f(Arkbilde->GetSizeX(), Arkbilde->GetSizeY()) / Arkskala;
	Bakkebilde = LesBilde(TEXT("bakke.png"), Bakkepensel, Bakkeskala); if (Bakkebilde) Bakkemaal = FVector2D(Bakkebilde->GetSizeX(), Bakkebilde->GetSizeY()) / Bakkeskala;
	TArray<FString> Linjer; FFileHelper::LoadFileToStringArray(Linjer, *(FPaths::ProjectContentDir() / TEXT("Bilder/ark.txt")));
	for (const FString& L : Linjer)
	{
		TArray<FString> D; L.ParseIntoArray(D, TEXT(" ")); if (D.Num() != 7 && D.Num() != 11) continue;
		const auto Tall = [&D](int32 I) { return FCString::Atof(*D[I]); };
		FFigur F{FVector2f(Tall(1), Tall(2)), FVector2f(Tall(3), Tall(4)), FVector2f(Tall(5), Tall(6))};
		if (D.Num() == 11) { const FVector2f Klipt(Tall(7), Tall(8)); F.Fra = F.Hjorne; F.Til = F.Hjorne + F.Storrelse; F.Hjorne = F.Hjorne - Klipt; F.Fot = F.Fot + Klipt; F.Storrelse = FVector2f(Tall(9), Tall(10)); }
		if (D[0].StartsWith(TEXT("#"))) Bokstaver[FMath::Clamp(FCString::Atoi(*D[0].Mid(1)), 0, 255)] = F; else Figurer.Add(D[0], F);
	}
	return Arkbilde && Bakkebilde && Figurer.Num() > 100;
}

const FFigur& UPensel::Finn(const FString& Navn) const
{
	if (const FFigur* F = Figurer.Find(Navn)) return *F;
	static TSet<FString> Meldt; if (!Meldt.Contains(Navn)) { Meldt.Add(Navn); ++Mangler; UE_LOG(LogTemp, Error, TEXT("MANGLER FIGUR %s"), *Navn); }
	static const FFigur Tom{FVector2f(0, 0), FVector2f(1, 1), FVector2f(0, 0)}; return Tom;
}

void UPensel::Ny(const FGeometry& Plass) { Brukt = 0; Vindu = FVector2D(Plass.GetLocalSize()); Flytting = Plass.GetAccumulatedRenderTransform(); }

UPensel::FBunke& UPensel::Bunke(const FSlateBrush& Bilde)
{
	if (Brukt > 0 && Bunker[Brukt - 1]->Bilde == &Bilde) return *Bunker[Brukt - 1];
	if (Brukt == Bunker.Num()) Bunker.Add(MakeUnique<FBunke>());
	FBunke& B = *Bunker[Brukt++]; B.Bilde = &Bilde; B.Punkter.Reset(); B.Tall.Reset(); return B;
}

void UPensel::Kvad(FBunke& B, const FVector2f (&P)[4], const FVector2f (&U)[4], const FColor& C)
{
	const SlateIndex N = B.Punkter.Num();
	for (int32 I = 0; I < 4; ++I) B.Punkter.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Flytting, P[I], U[I], FVector2f(1.0f, 1.0f), C));
	B.Tall.Append({N, N + 1, N + 2, N, N + 2, N + 3});
}

void UPensel::Bakke()
{
	const FVector2f P[4] = {Pa(FVector2D::ZeroVector), Pa(FVector2D(Bakkemaal.X, 0.0)), Pa(Bakkemaal), Pa(FVector2D(0.0, Bakkemaal.Y))}, U[4] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}}; Kvad(Bunke(Bakkepensel), P, U, FColor::White);
}

void UPensel::Figur(const FFigur& F, FVector2D Sted, const FStil& S)
{
	const double B = F.Storrelse.X * S.Skala.X, H = F.Storrelse.Y * S.Skala.Y, Fx = (S.bSpeil ? F.Storrelse.X - F.Fot.X : F.Fot.X) * S.Skala.X, Fy = F.Fot.Y * S.Skala.Y;
	const FVector2f M = Pa(Sted); const float Rom = static_cast<float>((B + H) * Skala);
	if (M.X < -Rom || M.Y < -Rom || M.X > Vindu.X + Rom || M.Y > Vindu.Y + Rom || S.Tone.A <= 0.003f) return;
	double Si, Co; FMath::SinCos(&Si, &Co, FMath::DegreesToRadians(S.Vinkel));
	const FVector2f A = (F.Fra - F.Hjorne) / F.Storrelse, E = (F.Til - F.Hjorne) / F.Storrelse; const float X0 = FMath::Max(0.0f, A.X), X1 = FMath::Min(1.0f, E.X), Y0 = FMath::Max(S.Topp, A.Y), Y1 = FMath::Min(S.Bunn, E.Y); if (X0 >= X1 || Y0 >= Y1) return;
	FVector2f P[4], U[4];
	for (int32 I = 0; I < 4; ++I)
	{
		const float H1 = (I == 1 || I == 2) != S.bSpeil ? X1 : X0, V = I > 1 ? Y1 : Y0; const double X = (S.bSpeil ? 1.0 - H1 : H1) * B - Fx + S.Svai * (1.0 - V), Y = V * H - Fy;
		P[I] = Pa(Sted + FVector2D(X * Co - Y * Si, X * Si + Y * Co)); U[I] = (F.Hjorne + FVector2f(H1, V) * F.Storrelse) / Arkmaal;
	}
	Kvad(Bunke(Ark), P, U, S.Tone.GetClamped().ToFColor(false));
}

void UPensel::Ikon(const FString& Navn, FVector2D Midten, double Side, const FLinearColor& Tone)
{
	const FFigur& F = Finn(Navn); const FVector2f A = FVector2f::Max(F.Fra, F.Hjorne), E = FVector2f::Min(F.Til, F.Hjorne + F.Storrelse), Str = E - A; FStil S; const double K = FMath::Min(1.0, Side / FMath::Max(Str.X, Str.Y)); S.Skala = FVector2D(K, K); S.Tone = Tone;
	Figur(F, Midten - FVector2D(A - F.Hjorne + Str * 0.5f - F.Fot) * K, S);
}

void UPensel::Flate(FVector2D Hjorne, FVector2D Storrelse, const FLinearColor& Tone)
{
	const FFigur& F = Finn(TEXT("hvit")); const FVector2f M = (F.Hjorne + F.Storrelse * 0.5f) / Arkmaal, U[4] = {M, M, M, M};
	const FVector2f P[4] = {Pa(Hjorne), Pa(Hjorne + FVector2D(Storrelse.X, 0.0)), Pa(Hjorne + Storrelse), Pa(Hjorne + FVector2D(0.0, Storrelse.Y))}; Kvad(Bunke(Ark), P, U, Tone.GetClamped().ToFColor(false));
}
void UPensel::Strek(FVector2D A, FVector2D B, double Tykk, const FLinearColor& Tone)
{
	const FFigur& F = Finn(TEXT("hvit")); const FVector2f M = (F.Hjorne + F.Storrelse * 0.5f) / Arkmaal, U[4] = {M, M, M, M}; const FVector2D T = (B - A).GetSafeNormal(), N = FVector2D(-T.Y, T.X) * Tykk * 0.5;
	const FVector2f P[4] = {Pa(A - N), Pa(B - N), Pa(B + N), Pa(A + N)}; Kvad(Bunke(Ark), P, U, Tone.GetClamped().ToFColor(false));
}

void UPensel::Panel(FVector2D H, FVector2D S, const FLinearColor& Tone, double Lofting)
{
	// ni deler av en avrundet flate, med skygge under
	const FFigur& F = Finn(TEXT("panel")); constexpr float K = 8.0f;
	const auto Tegn = [&](FVector2D O, const FLinearColor& T)
	{
		const double X[4] = {0.0, K, S.X - K, S.X}, Y[4] = {0.0, K, S.Y - K, S.Y}; const float Q[4] = {0.0f, K, F.Storrelse.X - K, F.Storrelse.X}; const FColor Fa = T.GetClamped().ToFColor(false);
		for (int32 J = 0; J < 3; ++J) for (int32 I = 0; I < 3; ++I)
		{
			FVector2f P[4], U[4]; for (int32 N = 0; N < 4; ++N) { const int32 A = I + (N == 1 || N == 2), B = J + (N > 1); P[N] = Pa(O + FVector2D(X[A], Y[B])); U[N] = (F.Hjorne + FVector2f(Q[A], Q[B])) / Arkmaal; }
			Kvad(Bunke(Ark), P, U, Fa);
		}
	};
	if (Lofting > 0.0) Tegn(H + FVector2D(0.0, Lofting), FLinearColor(0.02f, 0.02f, 0.06f, 0.55f * Tone.A));
	Tegn(H, Tone);
}

double UPensel::Bredde(const FString& Ord, double Storrelse) const
{
	double B = 0.0; for (const TCHAR C : Ord) B += (C == ' ' ? 3.0 : Bokstaver[C < 256 ? C : '?'].Storrelse.X) + 1.0;
	return FMath::Max(0.0, B - 1.0) * Storrelse;
}

void UPensel::Tekst(const FString& Ord, FVector2D Sted, const FLinearColor& Tone, double Str, double Justering, bool bSkygge)
{
	Sted.Y -= 1.5 * Str; // bokstavene har luft over seg i arket
	for (int32 Lag = bSkygge ? 0 : 1; Lag < 2; ++Lag)
	{
		const double Y = Sted.Y + (Lag ? 0.0 : Str), Yp = Pa(FVector2D(0.0, Y)).Y, Yhel = Y + (FMath::RoundToDouble(Yp) - Yp) / Skala; // på en hel piksel, så bokstavene blir like skarpe overalt
		double X = FMath::RoundToDouble(Sted.X - Bredde(Ord, Str) * Justering); FStil S; S.Skala = FVector2D(Str, Str); S.Tone = Lag ? Tone : FLinearColor(0.02f, 0.02f, 0.06f, 0.6f * Tone.A);
		for (const TCHAR C : Ord)
		{
			if (C == ' ') { X += 4.0 * Str; continue; }
			const FFigur& F = Bokstaver[C < 256 ? C : '?']; S.Topp = 0.5f / F.Storrelse.Y; Figur(F, FVector2D(X, Yhel), S); X += (F.Storrelse.X + 1.0) * Str;
		}
	}
}

void UPensel::Send(FSlateWindowElementList& Ut, const FGeometry& Plass, int32& Lag)
{
	for (int32 I = 0; I < Brukt; ++I) if (const FBunke& B = *Bunker[I]; !B.Tall.IsEmpty()) FSlateDrawElement::MakeCustomVerts(Ut, ++Lag, FSlateApplication::Get().GetRenderer()->GetResourceHandle(*B.Bilde), B.Punkter, B.Tall, nullptr, 0, 0);
}
