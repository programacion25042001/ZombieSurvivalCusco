// Zombie Survival Cusco - sobreviviente que hay que rescatar (Fase 9).
//
// Espera en su sitio hasta que un jugador habla con él (Interactuar). Después sigue al
// jugador más cercano que esté vivo usando la malla de navegación. Los zombis lo ignoran
// (persiguen a los jugadores), así que el reto es abrirle camino.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ZSCInteractable.h"
#include "ZSCAnimatedPawn.h"
#include "ZSCSurvivor.generated.h"

class UTextRenderComponent;

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCSurvivor : public ACharacter, public IZSCInteractable, public IZSCAnimatedPawn
{
	GENERATED_BODY()

public:
	AZSCSurvivor();

	virtual void Interact_Implementation(APawn* InstigatorPawn) override;
	virtual FText GetInteractionText_Implementation() const override;

	FName GetSurvivorId() const { return SurvivorId; }
	bool IsFollowing() const { return bFollowing; }
	const FString& GetDisplayName() const { return DisplayName; }

	/** Vuelve a esperar en su posición inicial (misión reiniciada). */
	void ResetToStart();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Sobreviviente")
	FName SurvivorId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Sobreviviente")
	FString DisplayName = TEXT("Sobreviviente");

	/** Distancia a la que se queda del jugador al seguirlo (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Sobreviviente")
	float FollowDistance = 250.f;

	UPROPERTY(VisibleAnywhere, Category = "ZSC|Sobreviviente")
	TObjectPtr<UTextRenderComponent> Label;

private:
	void UpdateFollow();
	APawn* FindLeader() const;

	bool bFollowing = false;
	FTransform StartTransform;
	FTimerHandle FollowTimer;
};
