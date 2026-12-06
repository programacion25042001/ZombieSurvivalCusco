// Zombie Survival Cusco - sobreviviente que hay que rescatar (Fase 9).

#include "ZSCSurvivor.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCAnimInstance.h"
#include "ZSCCharacter.h"
#include "ZSCInventoryComponent.h"
#include "ZSCMissionDirector.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AZSCSurvivor::AZSCSurvivor()
{
	PrimaryActorTick.bCanEverTick = false;
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = 450.f;

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MannyMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	if (MannyMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMeshAsset(MannyMesh.Object);
	}
	GetMesh()->SetAnimInstanceClass(UZSCAnimInstance::StaticClass());
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	// El rayo de interacción (Visibility) debe tocar al sobreviviente.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Nombre"));
	Label->SetupAttachment(GetCapsuleComponent());
	Label->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(20.f);
	Label->SetTextRenderColor(FColor(120, 220, 255));
	Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AZSCSurvivor::BeginPlay()
{
	Super::BeginPlay();
	StartTransform = GetActorTransform();
	Label->SetText(FText::FromString(DisplayName));

	// Ropa azul para distinguirlo de los zombis.
	USkeletalMeshComponent* MeshComp = GetMesh();
	for (int32 Index = 0; Index < MeshComp->GetNumMaterials(); ++Index)
	{
		if (UMaterialInterface* Material = MeshComp->GetMaterial(Index))
		{
			MeshComp->CreateDynamicMaterialInstance(Index, Material)->SetVectorParameterValue(TEXT("Paint Tint"), FLinearColor(0.1f, 0.35f, 0.85f));
		}
	}
	GetWorldTimerManager().SetTimer(FollowTimer, this, &AZSCSurvivor::UpdateFollow, 0.4f, true, 0.4f);
}

void AZSCSurvivor::Interact_Implementation(APawn* InstigatorPawn)
{
	if (bFollowing)
	{
		return;
	}
	bFollowing = true;
	UE_LOG(LogZSC, Log, TEXT("%s: %s sigue a los jugadores."), *GetNameSafe(this), *DisplayName);
	if (const AZSCCharacter* Player = Cast<AZSCCharacter>(InstigatorPawn))
	{
		Player->GetInventoryComponent()->Notify(FString::Printf(TEXT("%s: \"¡Gracias! Os sigo.\""), *DisplayName));
	}
	if (AZSCMissionDirector* Director = AZSCMissionDirector::Get(this))
	{
		Director->HandleSurvivorRescued(this);
	}
}

FText AZSCSurvivor::GetInteractionText_Implementation() const
{
	return bFollowing ? FText::GetEmpty() : FText::FromString(TEXT("Rescatar"));
}

APawn* AZSCSurvivor::FindLeader() const
{
	APawn* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < UGameplayStatics::GetNumPlayerControllers(this); ++Index)
	{
		AZSCCharacter* Player = Cast<AZSCCharacter>(UGameplayStatics::GetPlayerPawn(this, Index));
		if (!Player || Player->IsDead())
		{
			continue;
		}
		const float Dist = FVector::DistSquared(Player->GetActorLocation(), GetActorLocation());
		if (Dist < BestDist)
		{
			BestDist = Dist;
			Best = Player;
		}
	}
	return Best;
}

void AZSCSurvivor::UpdateFollow()
{
	AAIController* AI = Cast<AAIController>(GetController());
	if (!bFollowing || !AI)
	{
		return;
	}
	APawn* Leader = FindLeader();
	if (!Leader)
	{
		AI->StopMovement();
		return;
	}
	const float Dist = FVector::Dist(Leader->GetActorLocation(), GetActorLocation());
	// Corre si se queda atrás.
	GetCharacterMovement()->MaxWalkSpeed = Dist > 900.f ? 650.f : 450.f;
	if (Dist > FollowDistance)
	{
		AI->MoveToActor(Leader, FollowDistance * 0.8f, true, true, true);
	}
}

void AZSCSurvivor::ResetToStart()
{
	bFollowing = false;
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
	SetActorTransform(StartTransform, false, nullptr, ETeleportType::TeleportPhysics);
}
