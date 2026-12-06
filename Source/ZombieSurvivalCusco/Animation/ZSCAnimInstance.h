// Zombie Survival Cusco - instancia de animación del personaje humano.
//
// El grafo de animación está hecho en C++ (sin Animation Blueprint), así que no
// depende de nodos editados a mano en el editor:
//
//   DefaultSlot (montajes de cuerpo entero de fases futuras)
//     └─ Reacción a golpe (aditiva, cuerpo entero; no es un montaje, así no corta la recarga)
//          └─ Mezcla por huesos desde spine_01 (torso)
//          ├─ Base: piernas y cuerpo según estado
//          │    de pie (BS_Idle_Walk_Run) · agachado (BS_MM_CrouchStrafe)
//          │    inicio de salto · caída · muerte
//          └─ Torso: UpperBody slot (disparo, recarga)
//                 └─ pose de apuntar con rifle + aim offset vertical (AO_Rifle)
//
// Cada personaje tiene su propia instancia, así que en pantalla dividida las
// animaciones de cada jugador son independientes.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "ZSCAnimInstance.generated.h"

class UBlendSpace;
class UAnimSequenceBase;
class UAnimMontage;

UCLASS(Transient, Blueprintable)
class ZOMBIESURVIVALCUSCO_API UZSCAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UZSCAnimInstance();

	/** Slot del torso (disparo, recarga) del esqueleto SK_Mannequin. */
	static const FName UpperBodySlotName;  // "UpperBody"

	/** Slot de cuerpo entero (raíz del grafo). */
	static const FName FullBodySlotName;   // "DefaultSlot"

	/** Disparo (aditivo en el torso). */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Animacion")
	void PlayFire();

	/** Recarga en el torso. Devuelve la duración en segundos (0 si no hay animación). */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Animacion")
	float PlayReload();

	/** Animación de cuerpo entero en DefaultSlot (ataques de zombis). Devuelve la duración en segundos. */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Animacion")
	float PlayFullBody(UAnimSequenceBase* Anim, float PlayRate = 1.f);

	/** Animación de torso en el slot UpperBody (sacar arma...). Devuelve la duración en segundos. */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Animacion")
	float PlayUpperBody(UAnimSequenceBase* Anim, float PlayRate = 1.f);

	/** Cambia la pose de apuntar, el aim offset y las animaciones de disparo/recarga (arma equipada). */
	void SetWeaponAnims(UAnimSequenceBase* InAimPose, UBlendSpace* InAimOffset, UAnimSequenceBase* InFire, UAnimSequenceBase* InReload);

	/** Aumenta cada vez que cambian las animaciones del arma (el proxy las vuelve a leer). */
	int32 GetWeaponAnimsVersion() const { return WeaponAnimsVersion; }

	/** Reacción a un golpe (aditiva, cuerpo entero). */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Animacion")
	void PlayHitReact(bool bFromFront);

	// --- Recursos (se pueden cambiar en un Blueprint hijo) ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZSC|Locomocion")
	TObjectPtr<UBlendSpace> StandLocomotion;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZSC|Locomocion")
	TObjectPtr<UBlendSpace> CrouchLocomotion;

	/** Velocidad (cm/s) a la que la animación de agachado coincide con los pies. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZSC|Locomocion")
	float CrouchAnimSpeed = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZSC|Locomocion")
	TObjectPtr<UAnimSequenceBase> JumpStart;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZSC|Locomocion")
	TObjectPtr<UAnimSequenceBase> FallLoop;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZSC|Muerte")
	TObjectPtr<UAnimSequenceBase> DeathFront;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZSC|Muerte")
	TObjectPtr<UAnimSequenceBase> DeathBack;

	/** Pose del torso al apuntar (por defecto rifle; el arma equipada la cambia con SetWeaponAnims). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZSC|Apuntar")
	TObjectPtr<UAnimSequenceBase> AimPose;

	/** Aim offset vertical (aditivo en espacio de malla). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZSC|Apuntar")
	TObjectPtr<UBlendSpace> AimOffset;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZSC|Acciones")
	TObjectPtr<UAnimSequenceBase> FireAnim;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZSC|Acciones")
	TObjectPtr<UAnimSequenceBase> ReloadAnim;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZSC|Acciones")
	TObjectPtr<UAnimSequenceBase> HitReactFront;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZSC|Acciones")
	TObjectPtr<UAnimSequenceBase> HitReactBack;

	/** Golpe pedido en el hilo del juego; el proxy lo recoge en la siguiente actualización. */
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> PendingHitReact;

protected:
	int32 WeaponAnimsVersion = 0;

	virtual void NativeInitializeAnimation() override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};
