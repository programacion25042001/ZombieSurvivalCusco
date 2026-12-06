// Zombie Survival Cusco - efectos breves de disparo: trazadora e impacto.
// Prototipo con formas básicas y un material emisivo propio (M_ZSC_Destello);
// se puede sustituir por Niagara más adelante sin cambiar las armas.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZSCShotFX.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS(NotPlaceable, Transient)
class ZOMBIESURVIVALCUSCO_API AZSCShotFX : public AActor
{
	GENERATED_BODY()

public:
	AZSCShotFX();

	/** Línea de luz desde el cañón hasta el impacto (dura ~0,05 s). */
	static void SpawnTracer(UWorld* World, const FVector& Start, const FVector& End);

	/** Chispa (superficies) o salpicadura roja (cuerpos) en el punto de impacto. */
	static void SpawnImpact(UWorld* World, const FVector& Location, const FVector& Normal, bool bFlesh);

	virtual void Tick(float DeltaSeconds) override;

private:
	void Setup(UStaticMesh* Mesh, const FLinearColor& Color, float InLifetime, const FVector& InStartScale, const FVector& InEndScale);

	UPROPERTY(VisibleAnywhere, Category = "ZSC|Efectos")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MID;

	FLinearColor BaseColor = FLinearColor::White;
	FVector StartScale = FVector::OneVector;
	FVector EndScale = FVector::OneVector;
	float Lifetime = 0.05f;
	float Age = 0.f;
};
