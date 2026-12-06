// Zombie Survival Cusco - efectos breves de disparo.

#include "ZSCShotFX.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AZSCShotFX::AZSCShotFX()
{
	PrimaryActorTick.bCanEverTick = true;
	SetCanBeDamaged(false);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	RootComponent = Mesh;
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	Mesh->SetGenerateOverlapEvents(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FlashMat(TEXT("/Game/ZombieSurvivalCusco/Materials/M_ZSC_Destello.M_ZSC_Destello"));
	CylinderMesh = Cylinder.Object;
	SphereMesh = Sphere.Object;
	if (FlashMat.Succeeded())
	{
		Mesh->SetMaterial(0, FlashMat.Object);
	}
}

void AZSCShotFX::Setup(UStaticMesh* InMesh, const FLinearColor& Color, float InLifetime, const FVector& InStartScale, const FVector& InEndScale)
{
	Mesh->SetStaticMesh(InMesh);
	MID = Mesh->CreateAndSetMaterialInstanceDynamic(0);
	BaseColor = Color;
	Lifetime = InLifetime;
	StartScale = InStartScale;
	EndScale = InEndScale;
	Mesh->SetWorldScale3D(StartScale);
	if (MID)
	{
		MID->SetVectorParameterValue(TEXT("Color"), BaseColor);
	}
	SetLifeSpan(Lifetime + 0.05f);
}

void AZSCShotFX::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float T = FMath::Clamp(Age / FMath::Max(Lifetime, 0.01f), 0.f, 1.f);
	Mesh->SetWorldScale3D(FMath::Lerp(StartScale, EndScale, T));
	if (MID)
	{
		MID->SetVectorParameterValue(TEXT("Color"), BaseColor * (1.f - T));
	}
	if (T >= 1.f)
	{
		Mesh->SetVisibility(false);
	}
}

void AZSCShotFX::SpawnTracer(UWorld* World, const FVector& Start, const FVector& End)
{
	const FVector Delta = End - Start;
	const float Length = Delta.Size();
	if (!World || Length < 30.f)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// El cilindro del motor mide 100 cm a lo largo de Z.
	const FRotator Rotation = FRotationMatrix::MakeFromZ(Delta / Length).Rotator();
	if (AZSCShotFX* FX = World->SpawnActor<AZSCShotFX>(AZSCShotFX::StaticClass(), Start + Delta * 0.5f, Rotation, Params))
	{
		const FVector Scale(0.012f, 0.012f, Length / 100.f);
		FX->Setup(FX->CylinderMesh, FLinearColor(1.f, 0.75f, 0.35f), 0.05f, Scale, Scale * FVector(0.3f, 0.3f, 1.f));
	}
}

void AZSCShotFX::SpawnImpact(UWorld* World, const FVector& Location, const FVector& Normal, bool bFlesh)
{
	if (!World)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AZSCShotFX* FX = World->SpawnActor<AZSCShotFX>(AZSCShotFX::StaticClass(), Location + Normal * 2.f, FRotator::ZeroRotator, Params))
	{
		if (bFlesh)
		{
			FX->Setup(FX->SphereMesh, FLinearColor(0.6f, 0.02f, 0.01f), 0.15f, FVector(0.06f), FVector(0.2f));
		}
		else
		{
			FX->Setup(FX->SphereMesh, FLinearColor(1.f, 0.8f, 0.4f), 0.08f, FVector(0.05f), FVector(0.12f));
		}
	}
}
