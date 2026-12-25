#pragma once

#include "CoreMinimal.h"
#include "Rendering/RenderingCommon.h"
#include "Styling/SlateBrush.h"
#include "UObject/Object.h"

#include "Pensel.generated.h"

class FSlateWindowElementList;
struct FGeometry;
class UTexture2D;

// Storrelse og Fot er slik bildet ble tegnet. På arket er tomme kanter klippet bort: bare det mellom Fra og Til hører til bildet
struct FFigur { FVector2f Hjorne, Storrelse, Fot, Fra = FVector2f(-1.0e6f, -1.0e6f), Til = FVector2f(1.0e6f, 1.0e6f); };

/** Hvordan en figur skal stå. Sted er føttene. */
struct FStil
{
	FVector2D Skala = FVector2D(1.0, 1.0);
	double Vinkel = 0.0; // grader rundt føttene
	double Svai = 0.0;   // hvor langt toppen skyves bortover
	FLinearColor Tone = FLinearColor::White;
	float Topp = 0.0f, Bunn = 1.0f; // hvilken del av høyden som vises
	bool bSpeil = false;
};

/** Samler tusenvis av figurer fra ett bildeark i noen få kall til skjermkortet. Forenklet utgave av den i gårdsspillet. */
UCLASS()
class UPensel : public UObject
{
	GENERATED_BODY()

public:
	bool Start();
	void Ny(const FGeometry& Plass);
	/** Utsnittet av verden: Midt vises midt i vinduet, og hver piksel blir Skala stor. */
	void Kamera(FVector2D InMidt, double InSkala) { Midt = InMidt; Skala = InSkala; }
	void Bakke(); // hele kartet i ett bilde
	void Figur(const FFigur& F, FVector2D Sted, const FStil& Stil = FStil());
	void Figur(const FString& Navn, FVector2D Sted, const FStil& Stil = FStil()) { Figur(Finn(Navn), Sted, Stil); }
	/** Figuren krympet så den får plass i en rute med siden Side, midt på Midten. */
	void Ikon(const FString& Navn, FVector2D Midten, double Side, const FLinearColor& Tone = FLinearColor::White);
	void Flate(FVector2D Hjorne, FVector2D Storrelse, const FLinearColor& Tone);
	void Strek(FVector2D A, FVector2D B, double Tykk, const FLinearColor& Tone);
	void Panel(FVector2D Hjorne, FVector2D Storrelse, const FLinearColor& Tone, double Lofting = 3.0);
	void Tekst(const FString& Ord, FVector2D Sted, const FLinearColor& Tone, double Storrelse = 1.0, double Justering = 0.0, bool bSkygge = true);
	double Bredde(const FString& Ord, double Storrelse = 1.0) const;
	void Send(FSlateWindowElementList& Ut, const FGeometry& Plass, int32& Lag);
	const FFigur& Finn(const FString& Navn) const;
	bool bMangler() const { return Mangler > 0; }
	static FLinearColor Farge(uint32 Rgb, float Dekning = 1.0f) { return FLinearColor(((Rgb >> 16) & 255) / 255.0f, ((Rgb >> 8) & 255) / 255.0f, (Rgb & 255) / 255.0f, Dekning); }

	FVector2D Vindu = FVector2D(1280.0, 720.0);

private:
	struct FBunke { const FSlateBrush* Bilde = nullptr; TArray<FSlateVertex> Punkter; TArray<SlateIndex> Tall; };
	FBunke& Bunke(const FSlateBrush& Bilde); // alt med samme bilde etter hverandre går i samme kall
	void Kvad(FBunke& B, const FVector2f (&P)[4], const FVector2f (&U)[4], const FColor& C);
	FVector2f Pa(FVector2D V) const { return FVector2f((V - Midt) * Skala + Vindu * 0.5); }

	UPROPERTY(Transient) TObjectPtr<UTexture2D> Arkbilde;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> Bakkebilde;
	FSlateBrush Ark, Bakkepensel; FVector2f Arkmaal = FVector2f(2048.0f, 512.0f); FVector2D Bakkemaal = FVector2D(3072.0, 3072.0);
	TMap<FString, FFigur> Figurer; FFigur Bokstaver[256]; mutable int32 Mangler = 0;
	TArray<TUniquePtr<FBunke>> Bunker; int32 Brukt = 0; // i den rekkefølgen de skal tegnes
	FSlateRenderTransform Flytting;
	FVector2D Midt = FVector2D::ZeroVector;
	double Skala = 1.0;
};
