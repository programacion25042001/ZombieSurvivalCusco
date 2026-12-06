// Zombie Survival Cusco - personajes que se pueden elegir.

#include "ZSCCharacterProfiles.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const FZSCCharacterProfile Profiles[] = {
		{ TEXT("Mateo Quispe"), TEXT("Guía de turismo"),
		  TEXT("Conoce cada calle y pasaje del centro histórico."), false, FLinearColor(0.75f, 0.52f, 0.22f) },
		{ TEXT("Killa Mamani"), TEXT("Estudiante de medicina"),
		  TEXT("Hacía prácticas en la posta de salud cuando empezó todo."), true, FLinearColor(0.72f, 0.12f, 0.16f) },
		{ TEXT("Andrés Huamán"), TEXT("Policía municipal"),
		  TEXT("Estaba de guardia en la Plaza de Armas la primera noche."), false, FLinearColor(0.12f, 0.2f, 0.5f) },
		{ TEXT("Lucía Condori"), TEXT("Bombera voluntaria"),
		  TEXT("Sabe moverse entre escombros y edificios en ruinas."), true, FLinearColor(0.92f, 0.45f, 0.08f) },
	};
}

int32 ZSCProfiles::Num()
{
	return UE_ARRAY_COUNT(Profiles);
}

const FZSCCharacterProfile& ZSCProfiles::Get(int32 Index)
{
	return Profiles[FMath::Clamp(Index, 0, Num() - 1)];
}

USkeletalMesh* ZSCProfiles::LoadMesh(const FZSCCharacterProfile& Profile)
{
	return LoadObject<USkeletalMesh>(nullptr, Profile.bQuinn
		? TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple")
		: TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
}

void ZSCProfiles::ApplyToMesh(USkeletalMeshComponent* Mesh, int32 Index)
{
	if (!Mesh)
	{
		return;
	}
	const FZSCCharacterProfile& Profile = Get(Index);
	USkeletalMesh* Asset = LoadMesh(Profile);
	if (Asset && Mesh->GetSkeletalMeshAsset() != Asset)
	{
		Mesh->SetSkeletalMeshAsset(Asset);
		Mesh->EmptyOverrideMaterials();
	}

	static const FName TintParam(TEXT("Paint Tint"));
	for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
	{
		UMaterialInterface* Material = Mesh->GetMaterial(Slot);
		UMaterialInstanceDynamic* Dynamic = Cast<UMaterialInstanceDynamic>(Material);
		if (!Dynamic && Material)
		{
			Dynamic = Mesh->CreateDynamicMaterialInstance(Slot, Material);
		}
		if (Dynamic)
		{
			Dynamic->SetVectorParameterValue(TintParam, Profile.Tint);
		}
	}
}

FLinearColor ZSCProfiles::PlayerColor(int32 PlayerIndex)
{
	static const FLinearColor Colors[] = {
		FLinearColor(0.3f, 0.75f, 1.f), FLinearColor(1.f, 0.55f, 0.25f), FLinearColor(0.55f, 1.f, 0.45f), FLinearColor(1.f, 0.85f, 0.3f) };
	return Colors[FMath::Clamp(PlayerIndex - 1, 0, 3)];
}
