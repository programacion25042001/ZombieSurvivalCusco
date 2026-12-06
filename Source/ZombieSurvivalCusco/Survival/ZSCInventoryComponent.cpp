// Zombie Survival Cusco - inventario de un jugador.

#include "ZSCInventoryComponent.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCSurvivalComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UZSCInventoryComponent::UZSCInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	StartingItems = { { EZSCItemType::Bandage, 1 }, { EZSCItemType::Water, 1 } };
}

void UZSCInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	Slots.SetNum(NumSlots);
	for (const FZSCInventorySlot& Item : StartingItems)
	{
		AddItem(Item.Type, Item.Count);
	}
	LastMessage.Reset();
	LastMessageTime = -1000.0;
}

void UZSCInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (bUsing && GetWorld()->GetTimeSeconds() >= UseEndTime)
	{
		FinishUse();
	}
}

int32 UZSCInventoryComponent::AddItem(EZSCItemType Type, int32 Count)
{
	const int32 MaxStack = ZSC::GetItemInfo(Type).MaxStack;
	int32 Remaining = FMath::Max(0, Count);
	// Primero completar pilas existentes, luego casillas vacías.
	for (int32 Pass = 0; Pass < 2 && Remaining > 0; ++Pass)
	{
		for (FZSCInventorySlot& Slot : Slots)
		{
			const bool bMatch = Pass == 0 ? (!Slot.IsEmpty() && Slot.Type == Type) : Slot.IsEmpty();
			if (!bMatch)
			{
				continue;
			}
			if (Slot.IsEmpty())
			{
				Slot.Type = Type;
			}
			const int32 Added = FMath::Min(Remaining, MaxStack - Slot.Count);
			Slot.Count += Added;
			Remaining -= Added;
			if (Remaining == 0)
			{
				break;
			}
		}
	}
	const int32 Added = FMath::Max(0, Count) - Remaining;
	FixSelection();
	return Added;
}

int32 UZSCInventoryComponent::RemoveItem(EZSCItemType Type, int32 Count)
{
	int32 Remaining = FMath::Max(0, Count);
	// Quitar desde la última casilla (deja las primeras llenas).
	for (int32 Index = Slots.Num() - 1; Index >= 0 && Remaining > 0; --Index)
	{
		FZSCInventorySlot& Slot = Slots[Index];
		if (Slot.IsEmpty() || Slot.Type != Type)
		{
			continue;
		}
		const int32 Taken = FMath::Min(Remaining, Slot.Count);
		Slot.Count -= Taken;
		Remaining -= Taken;
	}
	FixSelection();
	return FMath::Max(0, Count) - Remaining;
}

int32 UZSCInventoryComponent::CountItem(EZSCItemType Type) const
{
	int32 Total = 0;
	for (const FZSCInventorySlot& Slot : Slots)
	{
		if (!Slot.IsEmpty() && Slot.Type == Type)
		{
			Total += Slot.Count;
		}
	}
	return Total;
}

int32 UZSCInventoryComponent::GetFreeSpaceFor(EZSCItemType Type) const
{
	const int32 MaxStack = ZSC::GetItemInfo(Type).MaxStack;
	int32 Space = 0;
	for (const FZSCInventorySlot& Slot : Slots)
	{
		if (Slot.IsEmpty())
		{
			Space += MaxStack;
		}
		else if (Slot.Type == Type)
		{
			Space += MaxStack - Slot.Count;
		}
	}
	return Space;
}

void UZSCInventoryComponent::FixSelection()
{
	if (!Slots.IsValidIndex(SelectedIndex))
	{
		SelectedIndex = 0;
	}
	if (Slots.IsValidIndex(SelectedIndex) && Slots[SelectedIndex].IsEmpty())
	{
		// Seleccionar la primera casilla con objetos (si hay alguna).
		for (int32 Index = 0; Index < Slots.Num(); ++Index)
		{
			if (!Slots[Index].IsEmpty())
			{
				SelectedIndex = Index;
				return;
			}
		}
	}
}

void UZSCInventoryComponent::CycleSelection(int32 Direction)
{
	if (Slots.Num() == 0 || bUsing)
	{
		return;
	}
	const int32 Step = Direction >= 0 ? 1 : -1;
	for (int32 Offset = 1; Offset <= Slots.Num(); ++Offset)
	{
		const int32 Index = (SelectedIndex + Step * Offset + Slots.Num() * 2) % Slots.Num();
		if (!Slots[Index].IsEmpty())
		{
			SelectedIndex = Index;
			UE_LOG(LogZSC, Log, TEXT("%s: selecciona %s (%d)."), *GetNameSafe(GetOwner()), ZSC::GetItemInfo(Slots[Index].Type).Name, Slots[Index].Count);
			return;
		}
	}
}

UZSCSurvivalComponent* UZSCInventoryComponent::GetSurvival() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UZSCSurvivalComponent>() : nullptr;
}

bool UZSCInventoryComponent::WouldHaveEffect(EZSCItemType Type, FString& OutReason) const
{
	const FZSCItemInfo& Info = ZSC::GetItemInfo(Type);
	const UZSCSurvivalComponent* Survival = GetSurvival();
	if (Info.bResource)
	{
		OutReason = FString::Printf(TEXT("%s: recurso, no se usa"), Info.Name);
		return false;
	}
	if (!Survival)
	{
		return false;
	}
	const bool bHeals = Info.Health > 0.f && Survival->GetHealth() < Survival->GetMaxHealth();
	const bool bFeeds = Info.Hunger > 0.f && Survival->GetHunger() < 99.f;
	const bool bHydrates = Info.Thirst > 0.f && Survival->GetThirst() < 99.f;
	if (!bHeals && !bFeeds && !bHydrates)
	{
		OutReason = Info.Health > 0.f && Info.Hunger <= 0.f ? TEXT("Salud completa")
			: (Info.Hunger > 0.f ? TEXT("No tienes hambre") : TEXT("No tienes sed"));
		return false;
	}
	return true;
}

bool UZSCInventoryComponent::UseSelected()
{
	if (!Slots.IsValidIndex(SelectedIndex) || Slots[SelectedIndex].IsEmpty())
	{
		Notify(TEXT("Inventario vacío"));
		return false;
	}
	return UseItem(Slots[SelectedIndex].Type);
}

bool UZSCInventoryComponent::UseItem(EZSCItemType Type)
{
	if (bUsing || CountItem(Type) <= 0)
	{
		return false;
	}
	FString Reason;
	if (!WouldHaveEffect(Type, Reason))
	{
		if (!Reason.IsEmpty())
		{
			Notify(Reason);
		}
		return false;
	}
	const FZSCItemInfo& Info = ZSC::GetItemInfo(Type);
	bUsing = true;
	UsingType = Type;
	UseStartTime = GetWorld()->GetTimeSeconds();
	UseEndTime = UseStartTime + Info.UseTime;
	UE_LOG(LogZSC, Log, TEXT("%s: usando %s (%.1f s)."), *GetNameSafe(GetOwner()), Info.Name, Info.UseTime);
	if (Info.UseTime <= 0.f)
	{
		FinishUse();
	}
	return true;
}

void UZSCInventoryComponent::FinishUse()
{
	bUsing = false;
	if (RemoveItem(UsingType, 1) <= 0)
	{
		return;
	}
	const FZSCItemInfo& Info = ZSC::GetItemInfo(UsingType);
	if (UZSCSurvivalComponent* Survival = GetSurvival())
	{
		Survival->Heal(Info.Health);
		Survival->Eat(Info.Hunger);
		Survival->Drink(Info.Thirst);
		Survival->RestoreStamina(Info.Stamina);
		UE_LOG(LogZSC, Log, TEXT("%s: usa %s. Salud %.0f, hambre %.0f, sed %.0f."), *GetNameSafe(GetOwner()), Info.Name,
			Survival->GetHealth(), Survival->GetHunger(), Survival->GetThirst());
	}
	Notify(FString::Printf(TEXT("Usado: %s"), Info.Name));
}

void UZSCInventoryComponent::CancelUse()
{
	if (bUsing)
	{
		bUsing = false;
		UE_LOG(LogZSC, Log, TEXT("%s: uso de %s cancelado."), *GetNameSafe(GetOwner()), ZSC::GetItemInfo(UsingType).Name);
	}
}

float UZSCInventoryComponent::GetUseProgress() const
{
	if (!bUsing || UseEndTime <= UseStartTime)
	{
		return 0.f;
	}
	return FMath::Clamp(static_cast<float>((GetWorld()->GetTimeSeconds() - UseStartTime) / (UseEndTime - UseStartTime)), 0.f, 1.f);
}

bool UZSCInventoryComponent::GiveSelectedTo(UZSCInventoryComponent* Other)
{
	if (!Other || Other == this || bUsing || !Slots.IsValidIndex(SelectedIndex) || Slots[SelectedIndex].IsEmpty())
	{
		return false;
	}
	const EZSCItemType Type = Slots[SelectedIndex].Type;
	const TCHAR* Name = ZSC::GetItemInfo(Type).Name;
	if (Other->AddItem(Type, 1) <= 0)
	{
		Notify(TEXT("Su inventario está lleno"));
		return false;
	}
	RemoveItem(Type, 1);
	Notify(FString::Printf(TEXT("Has dado: %s"), Name));
	Other->Notify(FString::Printf(TEXT("Te han dado: %s"), Name));
	UE_LOG(LogZSC, Log, TEXT("%s da %s a %s."), *GetNameSafe(GetOwner()), Name, *GetNameSafe(Other->GetOwner()));
	return true;
}

void UZSCInventoryComponent::Notify(const FString& Message)
{
	LastMessage = Message;
	LastMessageTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

float UZSCInventoryComponent::GetMessageAge() const
{
	return GetWorld() ? static_cast<float>(GetWorld()->GetTimeSeconds() - LastMessageTime) : 1000.f;
}
