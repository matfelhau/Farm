#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Kjerne/Klang.h"

#include "Lyd.generated.h"

class UAudioComponent;
class USoundWaveProcedural;

/** Spiller lydene og musikken fra Kjerne/Klang. */
UCLASS()
class ULyd : public UActorComponent
{
	GENERATED_BODY()

public:
	void Start();
	void Spill(klang::Effekt E, float Styrke = 1.0f);
	void Folg(float Natt); // hvert bilde. 0 er dag, 1 er natt
	bool bStille = false;

private:
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Stemmer;
	UPROPERTY() TArray<TObjectPtr<USoundWaveProcedural>> Bolger;
	TSharedPtr<klang::Bakgrunn> Bakgrunn;
	TArray<TArray<TArray<int16>>> Ferdige; TArray<double> Sist; int32 Neste = 0, Teller = 0;
};
