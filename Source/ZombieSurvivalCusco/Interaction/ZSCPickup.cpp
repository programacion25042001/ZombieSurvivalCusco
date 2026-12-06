// Zombie Survival Cusco - objeto recogible del mapa.

#include "ZSCPickup.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCCharacter.h"
#include "ZSCWeapon.h"
#include "ZSCWeaponComponent.h"
#include "ZSCInventoryComponent.h"
#include "ZSCAudioSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	FLinearColor ColorForType(EZSCWeaponType Type)
	{
		switch (Type)
		{
		case EZSCWeaponType::Shotgun: return FLinearColor(0.6f, 0.15f, 0.05f);
		case EZSCWeaponType::Rifle:   return FLinearColor(0.1f, 0.3f, 0.08f);
		default:                      return FLinearColor(0.15f, 0.2f, 0.45f);
		}
	}
}

AZSCPickup::AZSCPickup()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	RootComponent = Root;

	Box = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Caja"));
	Box->SetupAttachment(Root);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Game/ZombieSurvivalCusco/Materials/M_ZSC_Arma.M_ZSC_Arma"));
	Box->SetStaticMesh(Cube.Object);
	if (Mat.Succeeded())
	{
		Box->SetMaterial(0, Mat.Object);
	}
	// El rayo de interacción (Visibility) la encuentra; los personajes pasan por encima.
	Box->SetCollisionProfileName(TEXT("OverlapAll"));
	Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Box->SetGenerateOverlapEvents(false);
	Box->CanCharacterStepUpOn = ECB_No;

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Etiqueta"));
	Label->SetupAttachment(Root);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetVerticalAlignment(EVRTA_TextCenter);
	Label->SetWorldSize(14.f);
	Label->SetRelativeLocationAndRotation(FVector(0.f, 0.f, 70.f), FRotator(0.f, 180.f, 0.f)); // legible desde el inicio (-X)
	Label->SetTextRenderColor(FColor::White);
}

void AZSCPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateVisuals();
}

void AZSCPickup::UpdateVisuals()
{
	const bool bWeapon = Kind == EZSCPickupKind::Weapon;
	const bool bItem = Kind == EZSCPickupKind::Item;
	// Arma: peana baja; munición: caja; objeto: caja pequeña del color del objeto.
	Box->SetRelativeLocation(FVector(0.f, 0.f, bWeapon ? 5.f : (bItem ? 10.f : 12.f)));
	Box->SetRelativeScale3D(bWeapon ? FVector(0.5f, 0.5f, 0.1f) : (bItem ? FVector(0.25f, 0.25f, 0.2f) : FVector(0.35f, 0.25f, 0.24f)));
	if (UMaterialInstanceDynamic* MID = Box->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), bItem ? ZSC::GetItemInfo(ItemType).Color : ColorForType(WeaponType));
	}
	Label->SetText(GetInteractionText_Implementation());
}

void AZSCPickup::BeginPlay()
{
	Super::BeginPlay();
	RemainingItems = ItemCount;
	UpdateVisuals();

	if (Kind == EZSCPickupKind::Weapon)
	{
		FActorSpawnParameters Params;
		Params.Owner = this;
		Params.bDeferConstruction = true;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FTransform Spawn(GetActorRotation(), GetActorLocation() + FVector(0.f, 0.f, 40.f));
		DisplayWeapon = GetWorld()->SpawnActor<AZSCWeapon>(AZSCWeapon::StaticClass(), Spawn, Params);
		if (DisplayWeapon)
		{
			DisplayWeapon->SetWeaponType(WeaponType);
			DisplayWeapon->FinishSpawning(Spawn);
			DisplayWeapon->AttachToComponent(Root, FAttachmentTransformRules::KeepWorldTransform);
			// Centrar el modelo sobre la peana.
			DisplayWeapon->SetActorRelativeLocation(FVector(WeaponType == EZSCWeaponType::Pistol ? -6.f : -20.f, 0.f, 40.f));
		}
	}
}

void AZSCPickup::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(DisplayWeapon))
	{
		DisplayWeapon->Destroy();
	}
	Super::EndPlay(EndPlayReason);
}

void AZSCPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (DisplayWeapon && bAvailable)
	{
		// Gira alrededor del centro de la peana.
		const FRotator Spin(0.f, 90.f * DeltaSeconds, 0.f);
		const FVector Offset = DisplayWeapon->GetRootComponent()->GetRelativeLocation();
		DisplayWeapon->SetActorRelativeLocation(Spin.RotateVector(Offset));
		DisplayWeapon->AddActorLocalRotation(Spin);
	}
}

FText AZSCPickup::GetInteractionText_Implementation() const
{
	if (Kind == EZSCPickupKind::Item)
	{
		const int32 Count = HasActorBegunPlay() ? RemainingItems : ItemCount;
		const TCHAR* ItemName = ZSC::GetItemInfo(ItemType).Name;
		return FText::FromString(Count > 1 ? FString::Printf(TEXT("%s x%d"), ItemName, Count) : FString(ItemName));
	}
	const FString Name = ZSCWeaponTypeName(WeaponType);
	return FText::FromString(Kind == EZSCPickupKind::Weapon ? Name : FString::Printf(TEXT("Munición de %s"), *Name.ToLower()));
}

void AZSCPickup::Interact_Implementation(APawn* InstigatorPawn)
{
	const AZSCCharacter* Character = Cast<AZSCCharacter>(InstigatorPawn);
	UZSCWeaponComponent* Weapons = Character ? Character->GetWeaponComponent() : nullptr;
	UZSCInventoryComponent* Inventory = Character ? Character->GetInventoryComponent() : nullptr;
	if (!bAvailable || !Weapons || !Inventory)
	{
		return;
	}

	bool bTaken = false;
	if (Kind == EZSCPickupKind::Item)
	{
		const int32 Added = Inventory->AddItem(ItemType, RemainingItems);
		const TCHAR* ItemName = ZSC::GetItemInfo(ItemType).Name;
		if (Added <= 0)
		{
			Inventory->Notify(TEXT("Inventario lleno"));
			UE_LOG(LogZSC, Log, TEXT("%s: inventario lleno, no recoge %s."), *GetNameSafe(Character), ItemName);
			return;
		}
		Inventory->Notify(FString::Printf(TEXT("+%d %s"), Added, ItemName));
		UE_LOG(LogZSC, Log, TEXT("%s: recoge %d %s."), *GetNameSafe(Character), Added, ItemName);
		RemainingItems -= Added;
		if (RemainingItems > 0)
		{
			// No cabía todo: lo que sobra se queda en el suelo.
			Label->SetText(GetInteractionText_Implementation());
			return;
		}
		bTaken = true;
	}
	else if (Kind == EZSCPickupKind::Weapon)
	{
		const bool bHadIt = Weapons->HasWeapon(WeaponType);
		bTaken = Weapons->GiveWeapon(WeaponType);
		if (bTaken)
		{
			Inventory->Notify(FString::Printf(TEXT("+%s"), ZSCWeaponTypeName(WeaponType)));
		}
		if (bTaken && !bHadIt)
		{
			Weapons->EquipWeapon(WeaponType);
		}
	}
	else
	{
		const int32 Amount = AmmoAmount > 0 ? AmmoAmount : FZSCWeaponStats::ForType(WeaponType).AmmoBoxAmount;
		const int32 Added = Weapons->AddAmmo(WeaponType, Amount);
		bTaken = Added > 0;
		if (bTaken)
		{
			Inventory->Notify(FString::Printf(TEXT("+%d munición de %s"), Added, *FString(ZSCWeaponTypeName(WeaponType)).ToLower()));
		}
	}

	if (!bTaken)
	{
		Inventory->Notify(TEXT("Munición al máximo"));
		UE_LOG(LogZSC, Log, TEXT("%s: no necesita %s (munición al máximo)."), *GetNameSafe(Character), *GetInteractionText_Implementation().ToString());
		return;
	}
	if (const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this))
	{
		Audio->PlayAt(this, EZSCSound::Pickup, GetActorLocation(), 0.8f);
	}
	SetAvailable(false);
	if (RespawnTime > 0.f)
	{
		GetWorldTimerManager().SetTimer(RespawnTimer, this, &AZSCPickup::Respawn, RespawnTime, false);
	}
}

void AZSCPickup::Respawn()
{
	RemainingItems = ItemCount;
	Label->SetText(GetInteractionText_Implementation());
	SetAvailable(true);
}

void AZSCPickup::SetAvailable(bool bNewAvailable)
{
	bAvailable = bNewAvailable;
	Box->SetVisibility(bAvailable);
	Box->SetCollisionEnabled(bAvailable ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	Label->SetVisibility(bAvailable);
	if (DisplayWeapon)
	{
		DisplayWeapon->SetActorHiddenInGame(!bAvailable);
	}
}
