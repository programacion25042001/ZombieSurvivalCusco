// Zombie Survival Cusco - salud, resistencia, hambre y sed de un jugador.

#include "ZSCSurvivalComponent.h"
#include "ZombieSurvivalCusco.h"

UZSCSurvivalComponent::UZSCSurvivalComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UZSCSurvivalComponent::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	Stamina = MaxStamina;
	Hunger = 100.f;
	Thirst = 100.f;
}

void UZSCSurvivalComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (IsDepleted())
	{
		return;
	}

	// --- Resistencia ---
	if (bSprinting && Stamina > 0.f)
	{
		Stamina = FMath::Max(0.f, Stamina - SprintStaminaCost * DeltaTime);
		TimeSinceStaminaUse = 0.f;
		if (Stamina <= 0.f && !bExhausted)
		{
			bExhausted = true;
			UE_LOG(LogZSC, Log, TEXT("%s: agotado (sin resistencia)."), *GetNameSafe(GetOwner()));
		}
	}
	else
	{
		TimeSinceStaminaUse += DeltaTime;
		if (TimeSinceStaminaUse >= StaminaRegenDelay)
		{
			// Con hambre o sed bajas se recupera a la mitad.
			const float NeedFactor = (Hunger < LowNeedThreshold || Thirst < LowNeedThreshold) ? 0.5f : 1.f;
			Stamina = FMath::Min(MaxStamina, Stamina + StaminaRegen * NeedFactor * DeltaTime);
		}
	}
	if (bExhausted && Stamina >= ExhaustedRecoverAt)
	{
		bExhausted = false;
	}

	// --- Hambre y sed ---
	const float ScaledDelta = DeltaTime * NeedsTimeScale;
	const float PrevHunger = Hunger;
	const float PrevThirst = Thirst;
	Hunger = FMath::Max(0.f, Hunger - 100.f / (HungerMinutes * 60.f) * ScaledDelta);
	Thirst = FMath::Max(0.f, Thirst - 100.f / (ThirstMinutes * 60.f) * ScaledDelta * (bSprinting ? SprintThirstMultiplier : 1.f));
	if (PrevHunger >= LowNeedThreshold && Hunger < LowNeedThreshold)
	{
		UE_LOG(LogZSC, Log, TEXT("%s: tiene hambre."), *GetNameSafe(GetOwner()));
	}
	if (PrevThirst >= LowNeedThreshold && Thirst < LowNeedThreshold)
	{
		UE_LOG(LogZSC, Log, TEXT("%s: tiene sed."), *GetNameSafe(GetOwner()));
	}

	// A 0, cada necesidad quita salud.
	const int32 Starving = (Hunger <= 0.f ? 1 : 0) + (Thirst <= 0.f ? 1 : 0);
	if (Starving > 0)
	{
		Health = FMath::Max(0.f, Health - StarvationDamagePerSecond * Starving * ScaledDelta);
		if (Health <= 0.f)
		{
			UE_LOG(LogZSC, Log, TEXT("%s: muere de %s."), *GetNameSafe(GetOwner()), Hunger <= 0.f ? TEXT("hambre") : TEXT("sed"));
		}
		CheckDepleted();
	}
}

float UZSCSurvivalComponent::ApplyDamage(float Amount)
{
	if (Amount <= 0.f || IsDepleted())
	{
		return 0.f;
	}
	const float Applied = FMath::Min(Amount, Health);
	Health -= Applied;
	CheckDepleted();
	return Applied;
}

float UZSCSurvivalComponent::Heal(float Amount)
{
	if (Amount <= 0.f || IsDepleted())
	{
		return 0.f;
	}
	const float Applied = FMath::Min(Amount, MaxHealth - Health);
	Health += Applied;
	return Applied;
}

bool UZSCSurvivalComponent::TrySpendStamina(float Amount)
{
	if (bExhausted || Stamina < Amount)
	{
		return false;
	}
	Stamina -= Amount;
	TimeSinceStaminaUse = 0.f;
	return true;
}

void UZSCSurvivalComponent::RestoreStamina(float Amount)
{
	Stamina = FMath::Clamp(Stamina + Amount, 0.f, MaxStamina);
	if (bExhausted && Stamina >= ExhaustedRecoverAt)
	{
		bExhausted = false;
	}
}

void UZSCSurvivalComponent::SetValues(float NewHealth, float NewStamina, float NewHunger, float NewThirst)
{
	if (NewHealth >= 0.f && !IsDepleted()) { Health = FMath::Clamp(NewHealth, 0.f, MaxHealth); }
	if (NewStamina >= 0.f) { Stamina = FMath::Clamp(NewStamina, 0.f, MaxStamina); bExhausted = Stamina <= 0.f; }
	if (NewHunger >= 0.f) { Hunger = FMath::Clamp(NewHunger, 0.f, 100.f); }
	if (NewThirst >= 0.f) { Thirst = FMath::Clamp(NewThirst, 0.f, 100.f); }
	CheckDepleted();
}

void UZSCSurvivalComponent::CheckDepleted()
{
	if (Health <= 0.f && !bDepletedBroadcast)
	{
		bDepletedBroadcast = true;
		OnHealthDepleted.Broadcast();
	}
}
