// Zombie Survival Cusco - armas y munición de un jugador.

#include "ZSCWeaponComponent.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCWeapon.h"
#include "ZSCAnimInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "TimerManager.h"

UZSCWeaponComponent::UZSCWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	StartingWeapons = { EZSCWeaponType::Pistol };
	WeaponClass = AZSCWeapon::StaticClass();
	Weapons.SetNum(ZSC::NumWeaponTypes);
	ReserveAmmo.Init(0, ZSC::NumWeaponTypes);
}

void UZSCWeaponComponent::BeginPlay()
{
	Super::BeginPlay();
	Weapons.SetNum(ZSC::NumWeaponTypes);
	ReserveAmmo.SetNumZeroed(ZSC::NumWeaponTypes);
	for (EZSCWeaponType Type : StartingWeapons)
	{
		GiveWeapon(Type);
	}
	if (const ACharacter* Character = GetCharacter())
	{
		UE_LOG(LogZSC, Log, TEXT("%s: padre de weapon_r = %s"), *GetNameSafe(Character),
			*Character->GetMesh()->GetParentBone(TEXT("weapon_r")).ToString());
	}
	// Al empezar no se reproduce la animación de sacar el arma.
	EquipUntil = 0.0;
}

void UZSCWeaponComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Las armas pertenecen al personaje: desaparecen con él.
	for (AZSCWeapon* Weapon : Weapons)
	{
		if (IsValid(Weapon))
		{
			Weapon->Destroy();
		}
	}
	Super::EndPlay(EndPlayReason);
}

ACharacter* UZSCWeaponComponent::GetCharacter() const
{
	return Cast<ACharacter>(GetOwner());
}

UZSCAnimInstance* UZSCWeaponComponent::GetAnimInstance() const
{
	const ACharacter* Character = GetCharacter();
	return Character && Character->GetMesh() ? Cast<UZSCAnimInstance>(Character->GetMesh()->GetAnimInstance()) : nullptr;
}

AZSCWeapon* UZSCWeaponComponent::GetCurrentWeapon() const
{
	return Weapons.IsValidIndex(CurrentIndex) ? Weapons[CurrentIndex].Get() : nullptr;
}

bool UZSCWeaponComponent::HasWeapon(EZSCWeaponType Type) const
{
	const int32 Index = static_cast<int32>(Type);
	return Weapons.IsValidIndex(Index) && Weapons[Index] != nullptr;
}

int32 UZSCWeaponComponent::GetReserveAmmo(EZSCWeaponType Type) const
{
	const int32 Index = static_cast<int32>(Type);
	return ReserveAmmo.IsValidIndex(Index) ? ReserveAmmo[Index] : 0;
}

bool UZSCWeaponComponent::IsEquipping() const
{
	const UWorld* World = GetWorld();
	return World && World->GetTimeSeconds() < EquipUntil;
}

bool UZSCWeaponComponent::GiveWeapon(EZSCWeaponType Type)
{
	const int32 Index = static_cast<int32>(Type);
	if (!Weapons.IsValidIndex(Index))
	{
		return false;
	}
	if (Weapons[Index])
	{
		// Ya la tiene: se queda con su munición.
		return AddAmmo(Type, Weapons[Index]->GetStats().StartReserve) > 0;
	}

	ACharacter* Character = GetCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World)
	{
		return false;
	}
	UClass* Class = WeaponClass ? WeaponClass.Get() : AZSCWeapon::StaticClass();
	AZSCWeapon* Weapon = World->SpawnActorDeferred<AZSCWeapon>(Class, Character->GetActorTransform(), Character, Character,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Weapon)
	{
		return false;
	}
	Weapon->SetWeaponType(Type);
	Weapon->FinishSpawning(Character->GetActorTransform());
	Weapon->SetActorHiddenInGame(true);
	Weapons[Index] = Weapon;
	ReserveAmmo[Index] = FMath::Min(ReserveAmmo[Index] + Weapon->GetStats().StartReserve, Weapon->GetStats().MaxReserve);
	UE_LOG(LogZSC, Log, TEXT("%s: recoge %s (%d + %d)."), *GetNameSafe(Character), ZSCWeaponTypeName(Type),
		Weapon->GetAmmoInMagazine(), ReserveAmmo[Index]);

	if (CurrentIndex == INDEX_NONE)
	{
		EquipWeapon(Type);
	}
	return true;
}

int32 UZSCWeaponComponent::AddAmmo(EZSCWeaponType Type, int32 Amount)
{
	const int32 Index = static_cast<int32>(Type);
	if (!ReserveAmmo.IsValidIndex(Index) || Amount <= 0)
	{
		return 0;
	}
	const int32 Max = FZSCWeaponStats::ForType(Type).MaxReserve;
	const int32 Before = ReserveAmmo[Index];
	ReserveAmmo[Index] = FMath::Clamp(Before + Amount, 0, Max);
	const int32 Added = ReserveAmmo[Index] - Before;
	if (Added > 0)
	{
		UE_LOG(LogZSC, Log, TEXT("%s: +%d munición de %s (reserva %d/%d)."), *GetNameSafe(GetOwner()), Added,
			ZSCWeaponTypeName(Type), ReserveAmmo[Index], Max);
	}
	return Added;
}

bool UZSCWeaponComponent::EquipWeapon(EZSCWeaponType Type)
{
	const int32 Index = static_cast<int32>(Type);
	if (!Weapons.IsValidIndex(Index) || !Weapons[Index] || Index == CurrentIndex)
	{
		return false;
	}
	CancelReload();

	if (AZSCWeapon* Old = GetCurrentWeapon())
	{
		Old->SetActorHiddenInGame(true);
	}
	CurrentIndex = Index;
	AZSCWeapon* Weapon = Weapons[Index];
	Weapon->SetActorHiddenInGame(false);
	Weapon->AttachToOwnerMesh(GetCharacter() ? GetCharacter()->GetMesh() : nullptr, bInHand);
	ExtraSpread = 0.f;
	ApplyAnimSet();

	// Animación de sacar el arma (no se dispara mientras dura).
	float Duration = 0.4f;
	if (UZSCAnimInstance* Anim = GetAnimInstance())
	{
		if (UAnimSequenceBase* EquipAnim = Weapon->GetAnimSet().Equip)
		{
			Duration = FMath::Clamp(Anim->PlayUpperBody(EquipAnim, 1.5f), 0.2f, 0.8f);
		}
	}
	EquipUntil = GetWorld()->GetTimeSeconds() + Duration;
	Weapon->PlayEquipSound();
	UE_LOG(LogZSC, Log, TEXT("%s: equipa %s (%d/%d)."), *GetNameSafe(GetOwner()), ZSCWeaponTypeName(Type),
		Weapon->GetAmmoInMagazine(), ReserveAmmo[Index]);
	return true;
}

void UZSCWeaponComponent::CycleWeapon(int32 Direction)
{
	if (Direction == 0)
	{
		return;
	}
	const int32 Num = Weapons.Num();
	const int32 Start = CurrentIndex == INDEX_NONE ? 0 : CurrentIndex;
	for (int32 Step = 1; Step < Num; ++Step)
	{
		const int32 Index = ((Start + Step * FMath::Sign(Direction)) % Num + Num) % Num;
		if (Weapons[Index])
		{
			EquipWeapon(static_cast<EZSCWeaponType>(Index));
			return;
		}
	}
}

void UZSCWeaponComponent::ApplyAnimSet()
{
	const AZSCWeapon* Weapon = GetCurrentWeapon();
	UZSCAnimInstance* Anim = GetAnimInstance();
	if (Weapon && Anim)
	{
		const FZSCWeaponAnimSet& Set = Weapon->GetAnimSet();
		Anim->SetWeaponAnims(Set.AimPose, Set.AimOffset, Set.Fire, Set.Reload);
	}
}

float UZSCWeaponComponent::GetCurrentSpread(bool bAiming) const
{
	const AZSCWeapon* Weapon = GetCurrentWeapon();
	if (!Weapon)
	{
		return 0.f;
	}
	const FZSCWeaponStats& Stats = Weapon->GetStats();
	float Spread = (bAiming ? Stats.SpreadAim : Stats.SpreadHip) + ExtraSpread;
	// Moverse o saltar abre la dispersión; agacharse la cierra.
	if (const ACharacter* Character = GetCharacter())
	{
		const float Speed = Character->GetVelocity().Size2D();
		Spread += FMath::GetMappedRangeValueClamped(FVector2f(100.f, 600.f), FVector2f(0.f, 1.5f), Speed);
		if (Character->bIsCrouched)
		{
			Spread *= 0.75f;
		}
		if (Character->GetMovementComponent() && Character->GetMovementComponent()->IsFalling())
		{
			Spread += 3.f;
		}
	}
	return Spread;
}

bool UZSCWeaponComponent::HandleTrigger(bool bJustPressed, bool bAiming)
{
	AZSCWeapon* Weapon = GetCurrentWeapon();
	ACharacter* Character = GetCharacter();
	UWorld* World = GetWorld();
	if (!Weapon || !Character || !World || bReloading || IsEquipping())
	{
		return false;
	}
	const FZSCWeaponStats& Stats = Weapon->GetStats();
	if (!bJustPressed && !Stats.bAutomatic)
	{
		return false; // semiautomática: un disparo por pulsación
	}
	const double Now = World->GetTimeSeconds();
	if (Now - LastShotTime < Stats.FireInterval)
	{
		return false;
	}

	// Cargador vacío: clic y recarga automática si queda reserva.
	if (Weapon->GetAmmoInMagazine() <= 0)
	{
		if (bJustPressed)
		{
			Weapon->PlayDryFireSound();
			LastShotTime = Now;
			if (!StartReload())
			{
				UE_LOG(LogZSC, Log, TEXT("%s: %s sin munición."), *GetNameSafe(Character), ZSCWeaponTypeName(Weapon->GetWeaponType()));
			}
		}
		return false;
	}

	AController* Controller = Character->GetController();
	FVector ViewLocation;
	FRotator ViewRotation;
	if (Controller)
	{
		Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	else
	{
		ViewLocation = Character->GetPawnViewLocation();
		ViewRotation = Character->GetActorRotation();
	}

	// El arma pasa a la mano antes de disparar (el fogonazo sale del cañón).
	SetWeaponInHand(true);
	const float Spread = GetCurrentSpread(bAiming);
	if (!Weapon->Fire(ViewLocation, ViewRotation.Vector(), Character->GetPawnViewLocation(), Spread, Controller))
	{
		return false;
	}
	LastShotTime = Now;
	ExtraSpread = FMath::Min(ExtraSpread + Stats.SpreadPerShot, Stats.MaxExtraSpread);
	ApplyRecoil(Stats);
	if (UZSCAnimInstance* Anim = GetAnimInstance())
	{
		Anim->PlayFire();
	}
	UE_LOG(LogZSC, Verbose, TEXT("%s: dispara %s (%d/%d)."), *GetNameSafe(Character), ZSCWeaponTypeName(Weapon->GetWeaponType()),
		Weapon->GetAmmoInMagazine(), GetReserveAmmo(Weapon->GetWeaponType()));
	return true;
}

void UZSCWeaponComponent::ApplyRecoil(const FZSCWeaponStats& Stats)
{
	// Retroceso: la cámara de este jugador sube y se desvía un poco.
	ACharacter* Character = GetCharacter();
	AController* Controller = Character ? Character->GetController() : nullptr;
	if (!Controller)
	{
		return;
	}
	FRotator Rotation = Controller->GetControlRotation();
	const float Kick = FMath::FRandRange(Stats.RecoilPitchMin, Stats.RecoilPitchMax);
	Rotation.Pitch += Kick;
	// Parte del retroceso se recupera sola al soltar el gatillo.
	PendingRecoilRecovery = FMath::Min(PendingRecoilRecovery + Kick * 0.7f, 15.f);
	Rotation.Yaw += FMath::FRandRange(-Stats.RecoilYaw, Stats.RecoilYaw);
	Controller->SetControlRotation(Rotation);
}

bool UZSCWeaponComponent::StartReload()
{
	AZSCWeapon* Weapon = GetCurrentWeapon();
	if (!Weapon || bReloading || IsEquipping())
	{
		return false;
	}
	const EZSCWeaponType Type = Weapon->GetWeaponType();
	const int32 Index = static_cast<int32>(Type);
	if (Weapon->GetAmmoInMagazine() >= Weapon->GetStats().MagazineSize || ReserveAmmo[Index] <= 0)
	{
		return false;
	}

	float Duration = 1.5f;
	if (UZSCAnimInstance* Anim = GetAnimInstance())
	{
		const float AnimDuration = Anim->PlayReload();
		if (AnimDuration > 0.f)
		{
			Duration = AnimDuration;
		}
	}
	bReloading = true;
	SetWeaponInHand(true);
	Weapon->PlayReloadSound();
	GetWorld()->GetTimerManager().SetTimer(ReloadTimer, this, &UZSCWeaponComponent::FinishReload, Duration, false);
	UE_LOG(LogZSC, Log, TEXT("%s: recarga %s (%.1f s)."), *GetNameSafe(GetOwner()), ZSCWeaponTypeName(Type), Duration);
	return true;
}

void UZSCWeaponComponent::FinishReload()
{
	bReloading = false;
	AZSCWeapon* Weapon = GetCurrentWeapon();
	if (!Weapon)
	{
		return;
	}
	const int32 Index = static_cast<int32>(Weapon->GetWeaponType());
	const int32 Needed = Weapon->GetStats().MagazineSize - Weapon->GetAmmoInMagazine();
	const int32 Moved = FMath::Min(Needed, ReserveAmmo[Index]);
	Weapon->SetAmmoInMagazine(Weapon->GetAmmoInMagazine() + Moved);
	ReserveAmmo[Index] -= Moved;
	UE_LOG(LogZSC, Log, TEXT("%s: %s recargada (%d/%d)."), *GetNameSafe(GetOwner()), ZSCWeaponTypeName(Weapon->GetWeaponType()),
		Weapon->GetAmmoInMagazine(), ReserveAmmo[Index]);
}

void UZSCWeaponComponent::CancelReload()
{
	if (!bReloading)
	{
		return;
	}
	bReloading = false;
	GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
	if (UZSCAnimInstance* Anim = GetAnimInstance())
	{
		Anim->StopSlotAnimation(0.15f, UZSCAnimInstance::UpperBodySlotName);
	}
}

void UZSCWeaponComponent::OnOwnerDied()
{
	CancelReload();
}

void UZSCWeaponComponent::SetWeaponInHand(bool bNewInHand)
{
	AZSCWeapon* Weapon = GetCurrentWeapon();
	if (!Weapon)
	{
		return;
	}
	if (bNewInHand != bInHand || Weapon->GetAttachParentActor() != GetOwner())
	{
		bInHand = bNewInHand;
		Weapon->AttachToOwnerMesh(GetCharacter() ? GetCharacter()->GetMesh() : nullptr, bInHand);
	}
}

void UZSCWeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (const AZSCWeapon* Weapon = GetCurrentWeapon())
	{
		// La dispersión extra se recupera al dejar de disparar.
		ExtraSpread = FMath::Max(0.f, ExtraSpread - Weapon->GetStats().SpreadRecovery * DeltaTime);
	}

	// Recuperación del retroceso: la cámara baja poco a poco tras dejar de disparar.
	const UWorld* World = GetWorld();
	if (PendingRecoilRecovery > 0.f && World && World->GetTimeSeconds() - LastShotTime > 0.12)
	{
		const ACharacter* Character = GetCharacter();
		AController* Controller = Character ? Character->GetController() : nullptr;
		if (!Controller)
		{
			PendingRecoilRecovery = 0.f;
			return;
		}
		const float Step = FMath::Min(PendingRecoilRecovery, 12.f * DeltaTime);
		FRotator Rotation = Controller->GetControlRotation();
		Rotation.Pitch -= Step;
		Controller->SetControlRotation(Rotation);
		PendingRecoilRecovery -= Step;
	}
}

void UZSCWeaponComponent::SetHandAttachment(FName Bone, const FTransform& Offset)
{
	for (AZSCWeapon* Weapon : Weapons)
	{
		if (Weapon)
		{
			Weapon->SetHandAttachment(Bone, Offset);
		}
	}
	if (AZSCWeapon* Weapon = GetCurrentWeapon())
	{
		Weapon->AttachToOwnerMesh(GetCharacter() ? GetCharacter()->GetMesh() : nullptr, bInHand);
	}
}
