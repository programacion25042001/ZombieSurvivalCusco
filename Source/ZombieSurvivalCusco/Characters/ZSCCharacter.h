// Zombie Survival Cusco - personaje humano jugable en tercera persona.
// Cada jugador local controla su propia instancia: movimiento, cámara y
// estado (correr, agacharse, apuntar, recargar, salud) son independientes por personaje.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ZSCAnimatedPawn.h"
#include "ZSCCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UZSCWeaponComponent;
class UZSCSurvivalComponent;
class UZSCInventoryComponent;
class USpotLightComponent;
struct FInputActionValue;

UCLASS(config = Game)
class ZOMBIESURVIVALCUSCO_API AZSCCharacter : public ACharacter, public IZSCAnimatedPawn
{
	GENERATED_BODY()

public:
	AZSCCharacter();

	// IZSCAnimatedPawn
	virtual bool IsWeaponRaisedForAnim() const override { return IsWeaponRaised(); }
	virtual bool IsDeadForAnim() const override { return bIsDead; }
	virtual bool DiedFromFrontForAnim() const override { return bDiedFromFront; }

	USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	UFUNCTION(BlueprintPure, Category = "ZSC|Movimiento")
	bool IsSprinting() const { return bIsSprinting; }

	UFUNCTION(BlueprintPure, Category = "ZSC|Combate")
	bool IsAiming() const { return bIsAiming; }

	/** Arma levantada: apuntando o acaba de disparar. El personaje encara la cámara. */
	UFUNCTION(BlueprintPure, Category = "ZSC|Combate")
	bool IsWeaponRaised() const;

	UFUNCTION(BlueprintPure, Category = "ZSC|Combate")
	bool IsReloading() const;

	/** Prueba: el personaje no recibe daño (comando ZSCDios). */
	void SetInvulnerable(bool bNewInvulnerable) { bInvulnerable = bNewInvulnerable; }

	/** Apuntar o dejar de apuntar (lo usa la entrada y el comando de prueba ZSCApuntar). */
	void SetAiming(bool bAim) { if (bAim) { StartAim(); } else { StopAim(); } }

	/** Armas y munición de este jugador. */
	UZSCWeaponComponent* GetWeaponComponent() const { return Weapons; }

	UFUNCTION(BlueprintPure, Category = "ZSC|Salud")
	bool IsDead() const { return bIsDead; }

	/** true si el golpe mortal vino de frente (elige la animación de muerte). */
	UFUNCTION(BlueprintPure, Category = "ZSC|Salud")
	bool DiedFromFront() const { return bDiedFromFront; }

	UFUNCTION(BlueprintPure, Category = "ZSC|Salud")
	float GetHealth() const;

	/** Salud, resistencia, hambre y sed de este jugador. */
	UZSCSurvivalComponent* GetSurvivalComponent() const { return Survival; }

	/** Objetos de supervivencia de este jugador. */
	UZSCInventoryComponent* GetInventoryComponent() const { return Inventory; }

	/** Jugador vivo más cercano (otro personaje) a menos de MaxDistance cm, o nullptr. */
	AZSCCharacter* FindNearestTeammate(float MaxDistance) const;

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void PossessedBy(AController* NewController) override;

	/** Número de jugador (1-4) del que lo controla, 0 si nadie. */
	int32 GetPlayerNumber() const { return PlayerNumber; }
	/** Personaje elegido en el menú (ZSCCharacterProfiles). */
	int32 GetProfileIndex() const { return ProfileIndex; }
	/** Nombre del personaje elegido. */
	FString GetCharacterName() const;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	// --- Componentes de cámara ---

	/** Brazo de cámara: mantiene la cámara detrás del hombro y la acerca si choca con paredes. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZSC|Camara")
	TObjectPtr<USpringArmComponent> CameraBoom;

	/** Cámara de este jugador (en pantalla dividida, cada jugador ve a través de la suya). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZSC|Camara")
	TObjectPtr<UCameraComponent> FollowCamera;

	/** Armas, munición, recarga y retroceso (independientes por jugador). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZSC|Combate")
	TObjectPtr<UZSCWeaponComponent> Weapons;

	/** Salud, resistencia física, hambre y sed. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia")
	TObjectPtr<UZSCSurvivalComponent> Survival;

	/** Botiquines, comida, agua y recursos. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia")
	TObjectPtr<UZSCInventoryComponent> Inventory;

	/** Linterna: se enciende sola de noche y apunta hacia donde mira la cámara. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZSC|Ambiente")
	TObjectPtr<USpotLightComponent> Flashlight;

	// --- Acciones de entrada (Enhanced Input) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> MoveAction;

	/** Mirar con el joystick derecho del mando. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> LookAction;

	/** Mirar con el ratón. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> MouseLookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> CrouchAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> AimAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> ReloadAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> NextWeaponAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> PrevWeaponAction;

	/** Elegir arma directamente: 1 pistola, 2 escopeta, 3 rifle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TArray<TObjectPtr<UInputAction>> SelectWeaponActions;

	/** Usar el objeto seleccionado del inventario. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> UseItemAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> NextItemAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> PrevItemAction;

	/** Dar el objeto seleccionado al compañero más cercano. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TObjectPtr<UInputAction> GiveItemAction;

	// --- Ajustes de movimiento (cm/s) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Movimiento", meta = (ClampMin = "0"))
	float WalkSpeed = 350.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Movimiento", meta = (ClampMin = "0"))
	float SprintSpeed = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Movimiento", meta = (ClampMin = "0"))
	float CrouchSpeed = 175.f;

	/** Velocidad al apuntar (de pie). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Movimiento", meta = (ClampMin = "0"))
	float AimWalkSpeed = 250.f;

	// --- Cámara al apuntar ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Camara")
	float AimArmLength = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Camara")
	float AimFieldOfView = 70.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Camara")
	float CameraZoomSpeed = 10.f;

	// --- Combate (cadencia, daño y munición dependen del arma: ver ZSCWeaponTypes.h) ---

	/** Segundos que el arma sigue levantada después de disparar sin apuntar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Combate", meta = (ClampMin = "0"))
	float RaiseAfterFireTime = 1.0f;

	/** Distancia a la que los zombis oyen los pasos corriendo (cm). El ruido del disparo depende del arma. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Ruido", meta = (ClampMin = "0"))
	float SprintNoiseRange = 900.f;

	/** Distancia máxima para interactuar (cm, desde el personaje). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Interaccion", meta = (ClampMin = "0"))
	float InteractDistance = 250.f;

	/** Radio de la esfera de interacción (cm): margen para apuntar a objetos pequeños. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Interaccion", meta = (ClampMin = "0"))
	float InteractRadius = 20.f;

	// --- Supervivencia (valores en UZSCSurvivalComponent) ---

	/** Resistencia que cuesta un salto. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia", meta = (ClampMin = "0"))
	float JumpStaminaCost = 10.f;

	/** Distancia máxima para dar un objeto a un compañero (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia", meta = (ClampMin = "0"))
	float GiveItemDistance = 300.f;

	/** Velocidad mientras se usa un objeto (botiquín, comida...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia", meta = (ClampMin = "0"))
	float UseItemWalkSpeed = 150.f;

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartSprint();
	void StopSprint();
	void ToggleCrouch();
	void StartAim();
	void StopAim();
	void FirePressed();
	void FireHeld();
	void HandleFire(bool bJustPressed);
	void Reload();
	void NextWeapon();
	void PrevWeapon();
	void SelectWeapon1();
	void SelectWeapon2();
	void SelectWeapon3();
	void Interact();
	void TryJump();
	void UseItem();
	void NextItem();
	void PrevItem();
	void GiveItem();
	void Die(bool bFromFront);

	UFUNCTION()
	void HandleHealthDepleted();

	void UpdateMaxWalkSpeed();
	void UpdateRotationMode();
	class UZSCAnimInstance* GetZSCAnimInstance() const;

	bool bIsSprinting = false;
	bool bIsAiming = false;
	bool bIsDead = false;
	bool bInvulnerable = false;
	bool bDiedFromFront = true;
	bool bLastHitFromFront = true;
	double WeaponRaisedUntil = -1000.0;
	double NextFootstepNoiseTime = 0.0;
	/** Distancia recorrida desde el último paso (sonido de pasos). */
	float StepDistance = 0.f;
	int32 PlayerNumber = 0;
	int32 ProfileIndex = 0;
	void UpdateFootsteps(float DeltaSeconds);
	void UpdateFlashlight();
	float DefaultArmLength = 350.f;
	float DefaultFieldOfView = 90.f;
};
