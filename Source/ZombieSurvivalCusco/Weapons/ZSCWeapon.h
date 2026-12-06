// Zombie Survival Cusco - arma de fuego 3D (pistola, escopeta, rifle de asalto).
// Prototipo visual: el modelo se arma con formas básicas del motor; se puede
// sustituir por un modelo definitivo sin cambiar la lógica de disparo.
// Disparo por trazado (hitscan): desde la cámara del jugador se busca el punto
// apuntado y desde el personaje se comprueba que no haya una pared en medio.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZSCWeaponTypes.h"
#include "ZSCWeapon.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UAnimSequenceBase;
class UBlendSpace;
class USoundBase;
class USoundAttenuation;

/** Animaciones del personaje para un tipo de arma. */
USTRUCT(BlueprintType)
struct FZSCWeaponAnimSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animacion") TObjectPtr<UAnimSequenceBase> AimPose;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animacion") TObjectPtr<UBlendSpace> AimOffset;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animacion") TObjectPtr<UAnimSequenceBase> Fire;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animacion") TObjectPtr<UAnimSequenceBase> Reload;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animacion") TObjectPtr<UAnimSequenceBase> Equip;
};

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCWeapon : public AActor
{
	GENERATED_BODY()

public:
	AZSCWeapon();

	/** Cambia el tipo y aplica sus valores y su modelo. Llamar antes de BeginPlay (SpawnActorDeferred). */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Arma")
	void SetWeaponType(EZSCWeaponType NewType);

	UFUNCTION(BlueprintPure, Category = "ZSC|Arma")
	EZSCWeaponType GetWeaponType() const { return WeaponType; }

	const FZSCWeaponStats& GetStats() const { return Stats; }
	const FZSCWeaponAnimSet& GetAnimSet() const;

	UFUNCTION(BlueprintPure, Category = "ZSC|Arma")
	int32 GetAmmoInMagazine() const { return AmmoInMagazine; }

	void SetAmmoInMagazine(int32 Amount) { AmmoInMagazine = FMath::Clamp(Amount, 0, Stats.MagazineSize); }

	/**
	 * Dispara una vez (todos los perdigones) si queda munición en el cargador.
	 * ViewLocation/ViewDirection: cámara del jugador. TraceOrigin: punto del personaje desde el que se
	 * comprueba la línea de tiro. Spread: semiángulo de dispersión en grados.
	 */
	bool Fire(const FVector& ViewLocation, const FVector& ViewDirection, const FVector& TraceOrigin, float Spread, AController* InstigatorController);

	void PlayDryFireSound() const;
	void PlayReloadSound() const;
	void PlayEquipSound() const;

	/** Coloca el arma en la mano (arma levantada) o en la funda/espalda. */
	void AttachToOwnerMesh(USkeletalMeshComponent* OwnerMesh, bool bInHand);

	FVector GetMuzzleLocation() const;

	/** Ajuste de colocación en la mano (prueba en juego con el comando ZSCAjustarArma). */
	void SetHandAttachment(FName Bone, const FTransform& Offset) { HandBone = Bone; HandOffset = Offset; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Arma")
	EZSCWeaponType WeaponType = EZSCWeaponType::Pistol;

	/** Valores actuales (se rellenan desde el tipo). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "ZSC|Arma")
	FZSCWeaponStats Stats;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "ZSC|Arma")
	int32 AmmoInMagazine = 0;

	// --- Animaciones del personaje (pistola / armas largas) ---
	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Arma|Animacion")
	FZSCWeaponAnimSet PistolAnims;

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Arma|Animacion")
	FZSCWeaponAnimSet LongGunAnims;

	// --- Sonido (generado para el proyecto, ver Docs/ARQUITECTURA.md) ---
	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Arma|Sonido")
	TObjectPtr<USoundBase> PistolFireSound;

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Arma|Sonido")
	TObjectPtr<USoundBase> ShotgunFireSound;

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Arma|Sonido")
	TObjectPtr<USoundBase> RifleFireSound;

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Arma|Sonido")
	TObjectPtr<USoundBase> DryFireSound;

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Arma|Sonido")
	TObjectPtr<USoundBase> ReloadSound;

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Arma|Sonido")
	TObjectPtr<USoundAttenuation> ShotAttenuation;

	// --- Colocación en el esqueleto SK_Mannequin ---
	/** Hueso o socket de la mano derecha. (SKM_Manny_Simple no tiene el hueso weapon_r.) */
	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Arma|Colocacion")
	FName HandBone = TEXT("hand_r");

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Arma|Colocacion")
	FTransform HandOffset;

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Arma|Colocacion")
	FName PistolHolsterBone = TEXT("thigh_r");

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Arma|Colocacion")
	FTransform PistolHolsterOffset;

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Arma|Colocacion")
	FName BackHolsterBone = TEXT("spine_05");

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Arma|Colocacion")
	FTransform BackHolsterOffset;

private:
	void ApplyType();
	void ShowMuzzleFlash();
	void HideMuzzleFlash();
	USoundBase* GetFireSound() const;
	UStaticMeshComponent* CreatePart(const TCHAR* Name);
	static void SetPart(UStaticMeshComponent* Part, UStaticMesh* Mesh, const FVector& Location, const FVector& Size, const FRotator& Rotation, const FLinearColor& Color);

	UPROPERTY(VisibleAnywhere, Category = "ZSC|Arma")
	TObjectPtr<USceneComponent> Root;

	/** Piezas del modelo (formas básicas). */
	UPROPERTY(VisibleAnywhere, Category = "ZSC|Arma")
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	UPROPERTY(VisibleAnywhere, Category = "ZSC|Arma")
	TObjectPtr<UStaticMeshComponent> MuzzleFlash;

	UPROPERTY(VisibleAnywhere, Category = "ZSC|Arma")
	TObjectPtr<UPointLightComponent> MuzzleLight;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	FTimerHandle MuzzleFlashTimer;
	bool bTypeApplied = false;
};
