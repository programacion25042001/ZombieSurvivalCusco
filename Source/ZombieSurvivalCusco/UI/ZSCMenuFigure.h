// Zombie Survival Cusco - figura 3D del menú principal (Fase 10).
// Maniquí animado en la escena del menú: vista previa del personaje elegido por un
// jugador (PreviewSlot 1-4) o figura de decorado (PreviewSlot 0, p. ej. zombis en la niebla).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZSCMenuFigure.generated.h"

class USkeletalMeshComponent;
class UAnimSequenceBase;

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCMenuFigure : public AActor
{
	GENERATED_BODY()

public:
	AZSCMenuFigure();

	/** 1-4: muestra el personaje de ese jugador. 0: decorado con Tint. */
	int32 GetPreviewSlot() const { return PreviewSlot; }

	/** Cambia al personaje indicado (ZSCCharacterProfiles). */
	void ShowProfile(int32 ProfileIndex);

	/** Punto sobre la cabeza (para las etiquetas del menú). */
	FVector GetLabelLocation() const;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "ZSC|Menu")
	int32 PreviewSlot = 0;

	UPROPERTY(EditAnywhere, Category = "ZSC|Menu")
	FLinearColor Tint = FLinearColor(0.2f, 0.3f, 0.15f);

	UPROPERTY(EditAnywhere, Category = "ZSC|Menu")
	bool bQuinn = false;

	UPROPERTY(EditAnywhere, Category = "ZSC|Menu")
	float AnimPlayRate = 1.f;

	UPROPERTY(VisibleAnywhere, Category = "ZSC|Menu")
	TObjectPtr<USkeletalMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, Category = "ZSC|Menu")
	TObjectPtr<UAnimSequenceBase> IdleAnim;

private:
	void PlayIdle();
};
