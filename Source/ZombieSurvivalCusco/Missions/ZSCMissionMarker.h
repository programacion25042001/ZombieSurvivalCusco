// Zombie Survival Cusco - marcador de misión (Fase 9).
//
// Señala un lugar del mapa para los objetivos: zona a la que llegar, punto de entrega,
// pista que investigar o zona a defender. Cuando su objetivo está activo muestra una
// columna de luz visible desde lejos (y el HUD de cada jugador lo indica en pantalla).
// Si tiene objeto (PropSize > 0) se puede usar con Interactuar (E / Y-Triángulo).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZSCInteractable.h"
#include "ZSCMissionMarker.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class UMaterialInstanceDynamic;
class AZSCZombieSpawner;

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCMissionMarker : public AActor, public IZSCInteractable
{
	GENERATED_BODY()

public:
	AZSCMissionMarker();

	virtual void Interact_Implementation(APawn* InstigatorPawn) override;
	virtual FText GetInteractionText_Implementation() const override;

	FName GetMarkerId() const { return MarkerId; }
	FName GetGroup() const { return Group; }
	float GetRadius() const { return Radius; }
	const FString& GetStoryText() const { return StoryText; }
	AZSCZombieSpawner* GetWaveSpawner() const { return WaveSpawner; }

	/** true si el punto está dentro de la zona (radio en planta, ±6 m de altura). */
	bool IsInside(const FVector& Point) const;

	/** Muestra u oculta la columna de luz (objetivo activo). */
	void SetHighlighted(bool bNewHighlighted);

	/** Marca la pista/búsqueda como hecha (ya no se puede volver a usar). */
	void SetUsed(bool bNewUsed);
	bool IsUsed() const { return bUsed; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	FName MarkerId;

	/** Grupo para objetivos de interactuar con varios (p. ej. "Pista"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	FName Group;

	/** Radio de la zona (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión", meta = (ClampMin = "50"))
	float Radius = 500.f;

	/** Texto de la acción, p. ej. "Buscar medicinas". Vacío = no se puede interactuar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	FString ActionText;

	/** Texto de historia que ven todos al usarlo (pistas). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión", meta = (MultiLine = "true"))
	FString StoryText;

	/** Tamaño del objeto (caja) en cm; cero = sin objeto (solo zona). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	FVector PropSize = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	FLinearColor PropColor = FLinearColor(0.6f, 0.55f, 0.4f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	FLinearColor BeamColor = FLinearColor(1.f, 0.75f, 0.2f);

	/** Generador que manda las oleadas cuando se defiende esta zona. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	TObjectPtr<AZSCZombieSpawner> WaveSpawner;

	UPROPERTY(VisibleAnywhere, Category = "ZSC|Misión")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "ZSC|Misión")
	TObjectPtr<UStaticMeshComponent> Prop;

	UPROPERTY(VisibleAnywhere, Category = "ZSC|Misión")
	TObjectPtr<UStaticMeshComponent> Beam;

	UPROPERTY(VisibleAnywhere, Category = "ZSC|Misión")
	TObjectPtr<UTextRenderComponent> Label;

private:
	void UpdateVisuals();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PropMaterial;

	bool bHighlighted = false;
	bool bUsed = false;
};
