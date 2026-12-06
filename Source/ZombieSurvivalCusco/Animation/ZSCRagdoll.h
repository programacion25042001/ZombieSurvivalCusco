// Zombie Survival Cusco - paso a física (ragdoll) al morir.
// Las animaciones de muerte del maniquí terminan de pie y tambaleándose: están
// pensadas para continuar con un ragdoll (PA_Mannequin), que deja el cuerpo en el suelo.

#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"

namespace ZSC
{
	/** Segundos de animación de muerte antes de pasar a física. */
	inline constexpr float RagdollDelay = 0.55f;

	inline void StartRagdoll(USkeletalMeshComponent* Mesh)
	{
		if (!Mesh || !Mesh->GetPhysicsAsset())
		{
			return;
		}
		Mesh->SetCollisionProfileName(TEXT("Ragdoll"));
		// No bloquear la cámara de los jugadores con los cuerpos.
		Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Mesh->SetAllBodiesSimulatePhysics(true);
		Mesh->SetSimulatePhysics(true);
		Mesh->WakeAllRigidBodies();
		Mesh->bBlendPhysics = true;
	}
}
