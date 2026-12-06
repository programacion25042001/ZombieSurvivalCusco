// Zombie Survival Cusco - arma de fuego 3D.

#include "ZSCWeapon.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCShotFX.h"
#include "ZSCAudioSubsystem.h"
#include "ZSCCharacter.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/BlendSpace.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Perception/AISense_Hearing.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const TCHAR* ArmaMaterialPath = TEXT("/Game/ZombieSurvivalCusco/Materials/M_ZSC_Arma.M_ZSC_Arma");
	const TCHAR* DestelloMaterialPath = TEXT("/Game/ZombieSurvivalCusco/Materials/M_ZSC_Destello.M_ZSC_Destello");
	const FName ColorParam(TEXT("Color"));
	constexpr int32 NumParts = 6;

	const FLinearColor Metal(0.04f, 0.04f, 0.045f);
	const FLinearColor DarkMetal(0.015f, 0.015f, 0.018f);
	const FLinearColor Wood(0.18f, 0.08f, 0.03f);
	const FLinearColor Polymer(0.06f, 0.07f, 0.05f);

	template <typename T>
	T* LoadAsset(const TCHAR* Path)
	{
		ConstructorHelpers::FObjectFinder<T> Finder(Path);
		return Finder.Object;
	}
}

namespace
{
	/** Volumen de efectos de las opciones (1 si no hay subsistema de audio). */
	float EffectsVolume(const UObject* Context)
	{
		const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(Context);
		return Audio ? Audio->GetCategoryVolume(EZSCSoundCategory::Effects) : 1.f;
	}
}

AZSCWeapon::AZSCWeapon()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	RootComponent = Root;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ArmaMat(ArmaMaterialPath);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FlashMat(DestelloMaterialPath);
	CubeMesh = Cube.Object;
	CylinderMesh = Cylinder.Object;

	for (int32 Index = 0; Index < NumParts; ++Index)
	{
		UStaticMeshComponent* Part = CreatePart(*FString::Printf(TEXT("Pieza%d"), Index));
		if (ArmaMat.Succeeded())
		{
			Part->SetMaterial(0, ArmaMat.Object);
		}
		Parts.Add(Part);
	}

	// Fogonazo: esfera achatada con material emisivo aditivo + luz breve.
	MuzzleFlash = CreatePart(TEXT("Fogonazo"));
	MuzzleFlash->SetStaticMesh(Sphere.Object);
	if (FlashMat.Succeeded())
	{
		MuzzleFlash->SetMaterial(0, FlashMat.Object);
	}
	MuzzleFlash->SetVisibility(false);

	MuzzleLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LuzFogonazo"));
	MuzzleLight->SetupAttachment(Root);
	MuzzleLight->SetIntensity(20000.f);
	MuzzleLight->SetAttenuationRadius(600.f);
	MuzzleLight->SetLightColor(FLinearColor(1.f, 0.6f, 0.25f));
	MuzzleLight->SetCastShadows(false);
	MuzzleLight->SetVisibility(false);

	// --- Animaciones del maniquí de Epic (incluidas con UE5) ---
	const TCHAR* Base = TEXT("/Game/Characters/Mannequins/Anims/");
	auto Seq = [Base](const TCHAR* Rel) { return LoadAsset<UAnimSequenceBase>(*FString::Printf(TEXT("%s%s"), Base, Rel)); };
	auto BS = [Base](const TCHAR* Rel) { return LoadAsset<UBlendSpace>(*FString::Printf(TEXT("%s%s"), Base, Rel)); };
	PistolAnims.AimPose = Seq(TEXT("Pistol/MF_Pistol_Idle_ADS.MF_Pistol_Idle_ADS"));
	PistolAnims.AimOffset = BS(TEXT("Pistol/Aim/AO_Pistol.AO_Pistol"));
	PistolAnims.Fire = Seq(TEXT("Pistol/MM_Pistol_Fire.MM_Pistol_Fire"));
	PistolAnims.Reload = Seq(TEXT("Pistol/MM_Pistol_Reload.MM_Pistol_Reload"));
	PistolAnims.Equip = Seq(TEXT("Pistol/MM_Pistol_Equip.MM_Pistol_Equip"));
	LongGunAnims.AimPose = Seq(TEXT("Rifle/MF_Rifle_Idle_ADS.MF_Rifle_Idle_ADS"));
	LongGunAnims.AimOffset = BS(TEXT("Rifle/AIM/AO_Rifle.AO_Rifle"));
	LongGunAnims.Fire = Seq(TEXT("Rifle/MM_Rifle_Fire.MM_Rifle_Fire"));
	LongGunAnims.Reload = Seq(TEXT("Rifle/MM_Rifle_Reload.MM_Rifle_Reload"));
	LongGunAnims.Equip = Seq(TEXT("Rifle/MM_Rifle_Equip.MM_Rifle_Equip"));

	// --- Sonidos generados para el proyecto (Content/ZombieSurvivalCusco/Audio/Armas) ---
	const TCHAR* Audio = TEXT("/Game/ZombieSurvivalCusco/Audio/Armas/");
	auto Snd = [Audio](const TCHAR* Name) { return LoadAsset<USoundBase>(*FString::Printf(TEXT("%s%s.%s"), Audio, Name, Name)); };
	PistolFireSound = Snd(TEXT("S_Pistola_Disparo"));
	ShotgunFireSound = Snd(TEXT("S_Escopeta_Disparo"));
	RifleFireSound = Snd(TEXT("S_Rifle_Disparo"));
	DryFireSound = Snd(TEXT("S_Arma_Vacia"));
	ReloadSound = Snd(TEXT("S_Arma_Recarga"));
	ShotAttenuation = LoadAsset<USoundAttenuation>(TEXT("/Game/ZombieSurvivalCusco/Audio/Armas/ATT_ZSC_Disparo.ATT_ZSC_Disparo"));

	// --- Colocación (el modelo apunta hacia +X, culata en el origen) ---
	// Ajustado en juego con ZSCAjustarArma sobre hand_r (los ejes del hueso derecho apuntan hacia el codo).
	HandOffset = FTransform(FRotator(-30.f, 180.f, 0.f), FVector::ZeroVector);
	PistolHolsterOffset = FTransform(FRotator(0.f, 0.f, 90.f), FVector(0.f, 0.f, -14.f));
	BackHolsterOffset = FTransform(FRotator(0.f, 0.f, -45.f), FVector(-20.f, -25.f, 0.f));
}

UStaticMeshComponent* AZSCWeapon::CreatePart(const TCHAR* Name)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(Root);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCastShadow(true);
	Part->SetGenerateOverlapEvents(false);
	Part->CanCharacterStepUpOn = ECB_No;
	return Part;
}

void AZSCWeapon::SetPart(UStaticMeshComponent* Part, UStaticMesh* Mesh, const FVector& Location, const FVector& Size, const FRotator& Rotation, const FLinearColor& Color)
{
	// Size en cm; las formas básicas miden 100 cm.
	Part->SetStaticMesh(Mesh);
	Part->SetRelativeLocationAndRotation(Location, Rotation);
	Part->SetRelativeScale3D(Size / 100.f);
	Part->SetVisibility(true);
	if (UMaterialInstanceDynamic* MID = Part->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(ColorParam, Color);
	}
}

void AZSCWeapon::SetWeaponType(EZSCWeaponType NewType)
{
	WeaponType = NewType;
	bTypeApplied = false;
	ApplyType();
}

void AZSCWeapon::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyType();
}

void AZSCWeapon::BeginPlay()
{
	Super::BeginPlay();
	ApplyType();
	AmmoInMagazine = Stats.MagazineSize;
}

void AZSCWeapon::ApplyType()
{
	if (bTypeApplied)
	{
		return;
	}
	bTypeApplied = true;
	Stats = FZSCWeaponStats::ForType(WeaponType);

	for (UStaticMeshComponent* Part : Parts)
	{
		Part->SetVisibility(false);
	}
	// Los cilindros del motor van a lo largo de Z: se giran 90° para ir a lo largo de X (cañón).
	const FRotator AlongX(-90.f, 0.f, 0.f);
	FVector Muzzle;
	switch (WeaponType)
	{
	case EZSCWeaponType::Shotgun:
		SetPart(Parts[0], CubeMesh, FVector(8.f, 0.f, 3.f), FVector(30.f, 5.f, 7.f), FRotator::ZeroRotator, Metal);        // cajón
		SetPart(Parts[1], CylinderMesh, FVector(45.f, 0.f, 5.f), FVector(4.f, 4.f, 48.f), AlongX, DarkMetal);              // cañón
		SetPart(Parts[2], CubeMesh, FVector(36.f, 0.f, 0.5f), FVector(16.f, 5.5f, 5.f), FRotator::ZeroRotator, Wood);      // corredera
		SetPart(Parts[3], CubeMesh, FVector(-20.f, 0.f, -1.f), FVector(26.f, 4.5f, 9.f), FRotator(-8.f, 0.f, 0.f), Wood);  // culata
		SetPart(Parts[4], CubeMesh, FVector(0.f, 0.f, -4.f), FVector(4.f, 3.5f, 10.f), FRotator(-15.f, 0.f, 0.f), Wood);   // empuñadura
		Muzzle = FVector(70.f, 0.f, 5.f);
		break;
	case EZSCWeaponType::Rifle:
		SetPart(Parts[0], CubeMesh, FVector(12.f, 0.f, 3.f), FVector(42.f, 5.f, 9.f), FRotator::ZeroRotator, Polymer);     // cuerpo
		SetPart(Parts[1], CylinderMesh, FVector(48.f, 0.f, 4.f), FVector(3.f, 3.f, 34.f), AlongX, DarkMetal);              // cañón
		SetPart(Parts[2], CubeMesh, FVector(0.f, 0.f, -5.f), FVector(4.f, 3.5f, 11.f), FRotator(-15.f, 0.f, 0.f), DarkMetal); // empuñadura
		SetPart(Parts[3], CubeMesh, FVector(-20.f, 0.f, 1.f), FVector(20.f, 4.f, 8.f), FRotator::ZeroRotator, Polymer);    // culata
		SetPart(Parts[4], CubeMesh, FVector(16.f, 0.f, -6.f), FVector(5.f, 3.f, 14.f), FRotator(12.f, 0.f, 0.f), DarkMetal); // cargador
		SetPart(Parts[5], CubeMesh, FVector(12.f, 0.f, 9.f), FVector(10.f, 2.5f, 3.f), FRotator::ZeroRotator, DarkMetal);   // mira
		Muzzle = FVector(66.f, 0.f, 4.f);
		break;
	case EZSCWeaponType::Pistol:
	default:
		SetPart(Parts[0], CubeMesh, FVector(7.f, 0.f, 4.f), FVector(20.f, 3.5f, 4.5f), FRotator::ZeroRotator, Metal);       // corredera
		SetPart(Parts[1], CubeMesh, FVector(0.f, 0.f, -2.f), FVector(4.f, 3.f, 11.f), FRotator(-15.f, 0.f, 0.f), DarkMetal); // empuñadura
		SetPart(Parts[2], CubeMesh, FVector(5.f, 0.f, 0.5f), FVector(8.f, 1.f, 2.f), FRotator::ZeroRotator, DarkMetal);     // guardamonte
		Muzzle = FVector(18.f, 0.f, 4.f);
		break;
	}

	MuzzleFlash->SetRelativeLocation(Muzzle + FVector(6.f, 0.f, 0.f));
	MuzzleLight->SetRelativeLocation(Muzzle + FVector(10.f, 0.f, 0.f));
	const float FlashSize = WeaponType == EZSCWeaponType::Shotgun ? 1.4f : (WeaponType == EZSCWeaponType::Rifle ? 1.1f : 0.8f);
	MuzzleFlash->SetRelativeScale3D(FVector(0.16f, 0.08f, 0.08f) * FlashSize);
}

const FZSCWeaponAnimSet& AZSCWeapon::GetAnimSet() const
{
	return WeaponType == EZSCWeaponType::Pistol ? PistolAnims : LongGunAnims;
}

USoundBase* AZSCWeapon::GetFireSound() const
{
	switch (WeaponType)
	{
	case EZSCWeaponType::Shotgun: return ShotgunFireSound;
	case EZSCWeaponType::Rifle:   return RifleFireSound;
	default:                      return PistolFireSound;
	}
}

FVector AZSCWeapon::GetMuzzleLocation() const
{
	return MuzzleFlash->GetComponentLocation();
}

void AZSCWeapon::AttachToOwnerMesh(USkeletalMeshComponent* OwnerMesh, bool bInHand)
{
	if (!OwnerMesh)
	{
		return;
	}
	FName Bone = HandBone;
	FTransform Offset = HandOffset;
	if (!bInHand)
	{
		const bool bPistol = WeaponType == EZSCWeaponType::Pistol;
		Bone = bPistol ? PistolHolsterBone : BackHolsterBone;
		Offset = bPistol ? PistolHolsterOffset : BackHolsterOffset;
	}
	if (RootComponent->GetAttachParent() != OwnerMesh || RootComponent->GetAttachSocketName() != Bone)
	{
		AttachToComponent(OwnerMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Bone);
	}
	RootComponent->SetRelativeTransform(Offset);
}

bool AZSCWeapon::Fire(const FVector& ViewLocation, const FVector& ViewDirection, const FVector& TraceOrigin, float Spread, AController* InstigatorController)
{
	if (AmmoInMagazine <= 0)
	{
		return false;
	}
	--AmmoInMagazine;

	UWorld* World = GetWorld();
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ZSCShot), true);
	Params.AddIgnoredActor(this);
	Params.AddIgnoredActor(GetOwner());
	Params.bReturnPhysicalMaterial = false;

	const FVector Muzzle = GetMuzzleLocation();
	// Daño acumulado por actor (los perdigones de la escopeta se suman en un solo golpe).
	struct FPendingDamage { float Damage = 0.f; FHitResult Hit; FVector Direction; int32 Hits = 0; int32 Headshots = 0; };
	TMap<TWeakObjectPtr<AActor>, FPendingDamage> Pending;

	const float SpreadRad = FMath::DegreesToRadians(FMath::Max(Spread, 0.f));
	for (int32 Pellet = 0; Pellet < FMath::Max(1, Stats.Pellets); ++Pellet)
	{
		const FVector Dir = SpreadRad > 0.f ? FMath::VRandCone(ViewDirection, SpreadRad) : ViewDirection;

		// 1) Desde la cámara: ¿qué hay en la mira? (se empieza a la altura del personaje para no
		//    acertar a cosas entre la cámara y el personaje).
		const float SkipCamera = FMath::Max(0.f, FVector::DotProduct(TraceOrigin - ViewLocation, Dir));
		const FVector AimStart = ViewLocation + Dir * SkipCamera;
		const FVector AimEnd = AimStart + Dir * Stats.Range;
		FHitResult AimHit;
		const FVector AimPoint = World->LineTraceSingleByChannel(AimHit, AimStart, AimEnd, ZSC::ShotChannel, Params) ? AimHit.ImpactPoint : AimEnd;

		// 2) Desde el personaje hasta ese punto: si hay una pared en medio, el disparo da en la pared.
		const FVector ShotDir = (AimPoint - TraceOrigin).GetSafeNormal();
		const FVector ShotEnd = TraceOrigin + ShotDir * Stats.Range;
		FHitResult Hit;
		const bool bHit = World->LineTraceSingleByChannel(Hit, TraceOrigin, ShotEnd, ZSC::ShotChannel, Params);
		const FVector EndPoint = bHit ? Hit.ImpactPoint : ShotEnd;

		AZSCShotFX::SpawnTracer(World, Muzzle, EndPoint);
		if (!bHit)
		{
			continue;
		}

		AActor* HitActor = Hit.GetActor();
		const bool bFlesh = HitActor && HitActor->IsA<APawn>();
		AZSCShotFX::SpawnImpact(World, Hit.ImpactPoint, Hit.ImpactNormal, bFlesh);

		// Cuerpos con física (zombis caídos): empujón.
		if (UPrimitiveComponent* Comp = Hit.GetComponent())
		{
			if (Comp->IsSimulatingPhysics(Hit.BoneName))
			{
				Comp->AddImpulseAtLocation(ShotDir * Stats.ImpactImpulse, Hit.ImpactPoint, Hit.BoneName);
			}
		}

		// Sin fuego amigo: los jugadores no se hacen daño entre sí.
		if (!HitActor || !HitActor->CanBeDamaged() || HitActor->IsA<AZSCCharacter>())
		{
			continue;
		}
		const bool bHead = Hit.BoneName == TEXT("head");
		FPendingDamage& Entry = Pending.FindOrAdd(HitActor);
		Entry.Damage += Stats.Damage * (bHead ? Stats.HeadshotMultiplier : 1.f);
		Entry.Headshots += bHead ? 1 : 0;
		if (Entry.Hits++ == 0)
		{
			Entry.Hit = Hit;
			Entry.Direction = ShotDir;
		}
	}

	for (const TPair<TWeakObjectPtr<AActor>, FPendingDamage>& Pair : Pending)
	{
		if (AActor* Target = Pair.Key.Get())
		{
			const FPendingDamage& Entry = Pair.Value;
			UE_LOG(LogZSC, Log, TEXT("%s: %s acierta a %s (%d impacto(s), %d en la cabeza, %.0f de daño)."), *GetNameSafe(OwnerPawn),
				ZSCWeaponTypeName(WeaponType), *GetNameSafe(Target), Entry.Hits, Entry.Headshots, Entry.Damage);
			UGameplayStatics::ApplyPointDamage(Target, Entry.Damage, Entry.Direction, Entry.Hit, InstigatorController, OwnerPawn, UDamageType::StaticClass());
		}
	}

	ShowMuzzleFlash();
	if (USoundBase* Sound = GetFireSound())
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Muzzle, EffectsVolume(this), FMath::FRandRange(0.95f, 1.05f), 0.f, ShotAttenuation);
	}
	// Los zombis oyen el disparo.
	UAISense_Hearing::ReportNoiseEvent(this, TraceOrigin, 1.f, OwnerPawn, Stats.NoiseRange, TEXT("disparo"));
	return true;
}

void AZSCWeapon::ShowMuzzleFlash()
{
	MuzzleFlash->SetRelativeRotation(FRotator(0.f, 0.f, FMath::FRandRange(0.f, 360.f)));
	MuzzleFlash->SetVisibility(true);
	MuzzleLight->SetVisibility(true);
	GetWorldTimerManager().SetTimer(MuzzleFlashTimer, this, &AZSCWeapon::HideMuzzleFlash, 0.05f, false);
}

void AZSCWeapon::HideMuzzleFlash()
{
	MuzzleFlash->SetVisibility(false);
	MuzzleLight->SetVisibility(false);
}

void AZSCWeapon::PlayDryFireSound() const
{
	if (DryFireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DryFireSound, GetActorLocation(), EffectsVolume(this), 1.f, 0.f, ShotAttenuation);
	}
}

void AZSCWeapon::PlayReloadSound() const
{
	if (ReloadSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ReloadSound, GetActorLocation(), EffectsVolume(this), 1.f, 0.f, ShotAttenuation);
	}
}

void AZSCWeapon::PlayEquipSound() const
{
	if (ReloadSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ReloadSound, GetActorLocation(), 0.6f * EffectsVolume(this), 1.3f, 0.f, ShotAttenuation);
	}
}
