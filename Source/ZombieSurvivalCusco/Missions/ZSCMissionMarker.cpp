// Zombie Survival Cusco - marcador de misión (Fase 9).

#include "ZSCMissionMarker.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCMissionDirector.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float BeamHeight = 4000.f;
	constexpr float BeamRadius = 35.f;
}

AZSCMissionMarker::AZSCMissionMarker()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	RootComponent = Root;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PropMat(TEXT("/Game/ZombieSurvivalCusco/Materials/M_ZSC_Arma.M_ZSC_Arma"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BeamMat(TEXT("/Game/ZombieSurvivalCusco/Materials/M_ZSC_Destello.M_ZSC_Destello"));

	Prop = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Objeto"));
	Prop->SetupAttachment(Root);
	Prop->SetStaticMesh(CubeMesh.Object);
	Prop->SetMaterial(0, PropMat.Object);
	Prop->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Prop->SetCanEverAffectNavigation(false);

	Beam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ColumnaDeLuz"));
	Beam->SetupAttachment(Root);
	Beam->SetStaticMesh(CylinderMesh.Object);
	Beam->SetMaterial(0, BeamMat.Object);
	Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam->SetCastShadow(false);
	Beam->SetCanEverAffectNavigation(false);
	Beam->SetRelativeLocation(FVector(0.f, 0.f, BeamHeight * 0.5f));
	Beam->SetRelativeScale3D(FVector(BeamRadius / 50.f, BeamRadius / 50.f, BeamHeight / 100.f));
	Beam->SetHiddenInGame(true);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Texto"));
	Label->SetupAttachment(Root);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(22.f);
	Label->SetTextRenderColor(FColor(255, 220, 120));
	Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Label->SetHiddenInGame(true);
}

void AZSCMissionMarker::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateVisuals();
}

void AZSCMissionMarker::BeginPlay()
{
	Super::BeginPlay();
	if (Prop->GetMaterial(0))
	{
		PropMaterial = Prop->CreateDynamicMaterialInstance(0, Prop->GetMaterial(0));
	}
	if (UMaterialInterface* BeamBase = Beam->GetMaterial(0))
	{
		UMaterialInstanceDynamic* BeamMID = Beam->CreateDynamicMaterialInstance(0, BeamBase);
		BeamMID->SetVectorParameterValue(TEXT("Color"), BeamColor);
		BeamMID->SetScalarParameterValue(TEXT("Intensidad"), 3.f);
	}
	UpdateVisuals();
}

void AZSCMissionMarker::UpdateVisuals()
{
	const bool bHasProp = !PropSize.IsNearlyZero();
	Prop->SetVisibility(bHasProp);
	Prop->SetCollisionEnabled(bHasProp ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	if (bHasProp)
	{
		Prop->SetRelativeScale3D(PropSize / 100.f);
		Prop->SetRelativeLocation(FVector(0.f, 0.f, PropSize.Z * 0.5f));
	}
	if (PropMaterial)
	{
		PropMaterial->SetVectorParameterValue(TEXT("Color"), bUsed ? PropColor * 0.35f : PropColor);
	}
	Label->SetText(FText::FromString(ActionText));
	Label->SetRelativeLocation(FVector(0.f, 0.f, (bHasProp ? PropSize.Z : 0.f) + 60.f));
	Beam->SetHiddenInGame(!bHighlighted);
	Label->SetHiddenInGame(!(bHighlighted && !bUsed && !ActionText.IsEmpty()));
}

bool AZSCMissionMarker::IsInside(const FVector& Point) const
{
	const FVector Location = GetActorLocation();
	return FVector::Dist2D(Location, Point) <= Radius && FMath::Abs(Point.Z - Location.Z) < 600.f;
}

void AZSCMissionMarker::SetHighlighted(bool bNewHighlighted)
{
	if (bHighlighted != bNewHighlighted)
	{
		bHighlighted = bNewHighlighted;
		UpdateVisuals();
	}
}

void AZSCMissionMarker::SetUsed(bool bNewUsed)
{
	bUsed = bNewUsed;
	UpdateVisuals();
}

void AZSCMissionMarker::Interact_Implementation(APawn* InstigatorPawn)
{
	if (ActionText.IsEmpty())
	{
		return;
	}
	if (AZSCMissionDirector* Director = AZSCMissionDirector::Get(this))
	{
		Director->HandleMarkerInteraction(this, InstigatorPawn);
	}
}

FText AZSCMissionMarker::GetInteractionText_Implementation() const
{
	return bHighlighted && !bUsed ? FText::FromString(ActionText) : FText::GetEmpty();
}
