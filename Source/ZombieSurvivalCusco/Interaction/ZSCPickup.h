// Zombie Survival Cusco - objeto recogible del mapa: arma, caja de munición u objeto de
// supervivencia (botiquín, comida, agua, recursos).
// Se recoge con Interactuar (E / Y-Triángulo). Lo recibe solo el jugador que interactúa.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZSCInteractable.h"
#include "ZSCWeaponTypes.h"
#include "ZSCItemTypes.h"
#include "ZSCPickup.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class AZSCWeapon;

UENUM(BlueprintType)
enum class EZSCPickupKind : uint8
{
	Weapon UMETA(DisplayName = "Arma"),
	Ammo   UMETA(DisplayName = "Munición"),
	Item   UMETA(DisplayName = "Objeto de supervivencia"),
};

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCPickup : public AActor, public IZSCInteractable
{
	GENERATED_BODY()

public:
	AZSCPickup();

	virtual void Interact_Implementation(APawn* InstigatorPawn) override;
	virtual FText GetInteractionText_Implementation() const override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Recogible")
	EZSCPickupKind Kind = EZSCPickupKind::Ammo;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Recogible")
	EZSCWeaponType WeaponType = EZSCWeaponType::Pistol;

	/** Munición de la caja (0 = la cantidad por defecto del arma). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Recogible", meta = (ClampMin = "0", EditCondition = "Kind == EZSCPickupKind::Ammo"))
	int32 AmmoAmount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Recogible", meta = (EditCondition = "Kind == EZSCPickupKind::Item"))
	EZSCItemType ItemType = EZSCItemType::Medkit;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Recogible", meta = (ClampMin = "1", EditCondition = "Kind == EZSCPickupKind::Item"))
	int32 ItemCount = 1;

	/** Segundos hasta que vuelve a aparecer (0 = no vuelve). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Recogible", meta = (ClampMin = "0"))
	float RespawnTime = 30.f;

	UPROPERTY(VisibleAnywhere, Category = "ZSC|Recogible")
	TObjectPtr<USceneComponent> Root;

	/** Caja/peana: recibe el rayo de interacción. */
	UPROPERTY(VisibleAnywhere, Category = "ZSC|Recogible")
	TObjectPtr<UStaticMeshComponent> Box;

	UPROPERTY(VisibleAnywhere, Category = "ZSC|Recogible")
	TObjectPtr<UTextRenderComponent> Label;

private:
	void UpdateVisuals();
	void SetAvailable(bool bNewAvailable);
	void Respawn();

	/** Modelo del arma girando encima de la peana. */
	UPROPERTY(Transient)
	TObjectPtr<AZSCWeapon> DisplayWeapon;

	bool bAvailable = true;
	/** Objetos que quedan (si el inventario no tenía sitio para todos). */
	int32 RemainingItems = 0;
	FTimerHandle RespawnTimer;
};
