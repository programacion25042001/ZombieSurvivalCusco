// Zombie Survival Cusco - figura 3D del menú principal.

#include "ZSCMenuFigure.h"
#include "ZSCCharacterProfiles.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AZSCMenuFigure::AZSCMenuFigure()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Malla"));
	Mesh->SetupAttachment(RootComponent);
	// El maniquí mira hacia +Y: se gira para que mire al frente del actor (+X).
	Mesh->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Manny(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	if (Manny.Succeeded())
	{
		Mesh->SetSkeletalMeshAsset(Manny.Object);
	}
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> Idle(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
	IdleAnim = Idle.Object;
}

void AZSCMenuFigure::BeginPlay()
{
	Super::BeginPlay();
	if (PreviewSlot == 0)
	{
		if (bQuinn)
		{
			Mesh->SetSkeletalMeshAsset(ZSCProfiles::LoadMesh({ TEXT(""), TEXT(""), TEXT(""), true, Tint }));
		}
		static const FName TintParam(TEXT("Paint Tint"));
		for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
		{
			if (UMaterialInstanceDynamic* Dynamic = Mesh->CreateDynamicMaterialInstance(Slot, Mesh->GetMaterial(Slot)))
			{
				Dynamic->SetVectorParameterValue(TintParam, Tint);
			}
		}
	}
	PlayIdle();
}

void AZSCMenuFigure::ShowProfile(int32 ProfileIndex)
{
	ZSCProfiles::ApplyToMesh(Mesh, ProfileIndex);
	PlayIdle();
}

void AZSCMenuFigure::PlayIdle()
{
	if (IdleAnim)
	{
		Mesh->PlayAnimation(IdleAnim, true);
		Mesh->SetPlayRate(AnimPlayRate);
		// Que no vayan todos sincronizados.
		Mesh->SetPosition(FMath::FRandRange(0.f, 2.f), false);
	}
}

FVector AZSCMenuFigure::GetLabelLocation() const
{
	return GetActorLocation() + FVector(0.f, 0.f, 205.f * GetActorScale3D().Z);
}
