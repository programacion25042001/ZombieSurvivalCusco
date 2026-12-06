// Zombie Survival Cusco - instancia de animación del personaje humano (grafo en C++).

#include "ZSCAnimInstance.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCAnimatedPawn.h"
#include "GameFramework/Character.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNode_SequencePlayer.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/BlendSpace.h"
#include "AnimNodes/AnimNode_BlendSpacePlayer.h"
#include "AnimNodes/AnimNode_LayeredBoneBlend.h"
#include "AnimNodes/AnimNode_MultiWayBlend.h"
#include "AnimNodes/AnimNode_SequenceEvaluator.h"
#include "AnimNodes/AnimNode_Slot.h"
#include "AnimationRuntime.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"

const FName UZSCAnimInstance::FullBodySlotName(TEXT("DefaultSlot"));
const FName UZSCAnimInstance::UpperBodySlotName(TEXT("UpperBody"));

namespace
{
	/** Estados de la parte inferior (índices de la mezcla de estados). */
	enum EZSCLocoState : int32
	{
		Loco_Stand = 0,
		Loco_Crouch,
		Loco_JumpStart,
		Loco_Fall,
		Loco_Death,
		Loco_Num
	};

	/**
	 * Suma una pose aditiva sobre una pose base: en espacio de malla (aim offset) o
	 * local (reacciones a golpes). Equivale a los nodos "Aim Offset"/"Apply Additive"
	 * del editor, pero sin datos "plegados" del Animation Blueprint, por lo que
	 * funciona en un grafo hecho en C++.
	 */
	struct FZSCAnimNode_Additive : public FAnimNode_Base
	{
		FPoseLink BasePose;
		FPoseLink AdditivePose;
		float Alpha = 0.f;
		bool bMeshSpace = true;

		virtual void Initialize_AnyThread(const FAnimationInitializeContext& Context) override
		{
			FAnimNode_Base::Initialize_AnyThread(Context);
			BasePose.Initialize(Context);
			AdditivePose.Initialize(Context);
		}

		virtual void CacheBones_AnyThread(const FAnimationCacheBonesContext& Context) override
		{
			BasePose.CacheBones(Context);
			AdditivePose.CacheBones(Context);
		}

		virtual void Update_AnyThread(const FAnimationUpdateContext& Context) override
		{
			BasePose.Update(Context);
			if (FAnimWeight::IsRelevant(Alpha))
			{
				AdditivePose.Update(Context.FractionalWeight(Alpha));
			}
		}

		virtual void Evaluate_AnyThread(FPoseContext& Output) override
		{
			BasePose.Evaluate(Output);
			if (FAnimWeight::IsRelevant(Alpha))
			{
				FPoseContext AdditiveContext(Output);
				AdditivePose.Evaluate(AdditiveContext);

				FAnimationPoseData BaseData(Output);
				const FAnimationPoseData AdditiveData(AdditiveContext);
				if (bMeshSpace)
				{
					FAnimationRuntime::AccumulateMeshSpaceRotationAdditiveToLocalPose(BaseData, AdditiveData, Alpha);
					Output.Pose.NormalizeRotations();
				}
				else
				{
					FAnimationRuntime::AccumulateAdditivePose(BaseData, AdditiveData, Alpha, AAT_LocalSpaceBase);
					Output.Pose.NormalizeRotations();
				}
			}
		}

		virtual void GatherDebugData(FNodeDebugData& DebugData) override
		{
			DebugData.AddDebugItem(FString::Printf(TEXT("ZSC Additive %s (Alpha %.2f)"), bMeshSpace ? TEXT("malla") : TEXT("local"), Alpha));
			BasePose.GatherDebugData(DebugData);
			AdditivePose.GatherDebugData(DebugData.BranchFlow(Alpha));
		}
	};

	/** Datos del personaje copiados en el hilo del juego antes de actualizar la animación. */
	struct FZSCAnimCharacterState
	{
		float Speed = 0.f;
		float Direction = 0.f;
		float VerticalSpeed = 0.f;
		float AimPitch = 0.f;
		bool bCrouched = false;
		bool bInAir = false;
		bool bWeaponUp = false;
		bool bDead = false;
		bool bDeathFront = true;
	};
}

/**
 * Proxy de animación: contiene los nodos del grafo y se actualiza en el hilo
 * de animación (worker) con los datos copiados del personaje.
 */
struct FZSCAnimInstanceProxy : public FAnimInstanceProxy
{
	explicit FZSCAnimInstanceProxy(UAnimInstance* InAnimInstance)
		: FAnimInstanceProxy(InAnimInstance)
	{
	}

protected:
	virtual void Initialize(UAnimInstance* InAnimInstance) override
	{
		const UZSCAnimInstance* Owner = CastChecked<UZSCAnimInstance>(InAnimInstance);

		// --- Parte inferior: un reproductor por estado ---
		StandNode.SetBlendSpace(Owner->StandLocomotion);
		StandNode.SetLoop(true);
		CrouchNode.SetBlendSpace(Owner->CrouchLocomotion);
		CrouchNode.SetLoop(true);

		// Los evaluadores reciben el tiempo explícito (limitado a la duración), así no se repiten.
		JumpStartNode.SetSequence(Owner->JumpStart);
		FallNode.SetSequence(Owner->FallLoop);
		FallNode.SetLoopAnimation(true);
		DeathNode.SetSequence(Owner->DeathFront);

		LocoBlend.ResetPoses();
		LocoBlend.bNormalizeAlpha = true;
		FAnimNode_Base* const StateNodes[Loco_Num] = { &StandNode, &CrouchNode, &JumpStartNode, &FallNode, &DeathNode };
		for (int32 Index = 0; Index < Loco_Num; ++Index)
		{
			LocoBlend.AddPose();
			LocoBlend.Poses[Index].SetLinkNode(StateNodes[Index]);
			LocoBlend.DesiredAlphas[Index] = Index == Loco_Stand ? 1.f : 0.f;
			StateWeights[Index] = LocoBlend.DesiredAlphas[Index];
		}

		// --- Torso: pose de apuntar + aim offset, con slot para disparo/recarga ---
		AimPoseNode.SetSequence(Owner->AimPose);
		AimPoseNode.SetLoopAnimation(true);
		AimOffsetNode.SetBlendSpace(Owner->AimOffset);
		AimOffsetNode.SetLoop(true);
		AimAdditive.BasePose.SetLinkNode(&AimPoseNode);
		AimAdditive.AdditivePose.SetLinkNode(&AimOffsetNode);

		UpperBodySlot.SlotName = UZSCAnimInstance::UpperBodySlotName;
		UpperBodySlot.Source.SetLinkNode(&AimAdditive);

		// --- Mezcla por huesos: del spine_01 hacia arriba manda el torso ---
		UpperBodyBlend.BasePose.SetLinkNode(&LocoBlend);
		UpperBodyBlend.BlendPoses.Reset();
		UpperBodyBlend.BlendWeights.Reset();
		UpperBodyBlend.LayerSetup.Reset();
		UpperBodyBlend.BlendPoses.AddDefaulted();
		UpperBodyBlend.BlendWeights.Add(0.f);
		FInputBlendPose& Layer = UpperBodyBlend.LayerSetup.AddDefaulted_GetRef();
		FBranchFilter& Filter = Layer.BranchFilters.AddDefaulted_GetRef();
		Filter.BoneName = TEXT("spine_01");
		Filter.BlendDepth = 0;
		// El hueso del arma (weapon_r) cuelga de la raíz en SK_Mannequin: también lo mueven las animaciones de torso.
		FBranchFilter& WeaponFilter = Layer.BranchFilters.AddDefaulted_GetRef();
		WeaponFilter.BoneName = TEXT("weapon_r");
		WeaponFilter.BlendDepth = 0;
		UpperBodyBlend.BlendPoses[0].SetLinkNode(&UpperBodySlot);
		UpperBodyBlend.bMeshSpaceRotationBlend = true;

		// --- Reacción a golpes: aditiva local sobre todo el cuerpo ---
		HitNode.SetSequence(Owner->HitReactFront);
		HitAdditive.bMeshSpace = false;
		HitAdditive.BasePose.SetLinkNode(&UpperBodyBlend);
		HitAdditive.AdditivePose.SetLinkNode(&HitNode);

		// --- Raíz: slot de cuerpo entero ---
		FullBodySlot.SlotName = UZSCAnimInstance::FullBodySlotName;
		FullBodySlot.Source.SetLinkNode(&HitAdditive);

		JumpStartLength = Owner->JumpStart ? Owner->JumpStart->GetPlayLength() : 0.f;
		CrouchAnimSpeed = FMath::Max(1.f, Owner->CrouchAnimSpeed);

		// La base registra el nodo raíz (GetCustomRootNode) y los slots.
		FAnimInstanceProxy::Initialize(InAnimInstance);
	}

	virtual FAnimNode_Base* GetCustomRootNode() override
	{
		return &FullBodySlot;
	}

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);

		UZSCAnimInstance* Owner = CastChecked<UZSCAnimInstance>(InAnimInstance);
		FZSCAnimCharacterState NewState;

		// El arma equipada cambió: nueva pose de apuntar y aim offset.
		if (Owner->GetWeaponAnimsVersion() != WeaponAnimsVersion)
		{
			WeaponAnimsVersion = Owner->GetWeaponAnimsVersion();
			AimPoseNode.SetSequence(Owner->AimPose);
			AimOffsetNode.SetBlendSpace(Owner->AimOffset);
		}

		// Golpe nuevo: reinicia la reacción (sustituye a la anterior si aún sonaba).
		if (UAnimSequenceBase* Hit = Owner->PendingHitReact.Get())
		{
			HitNode.SetSequence(Hit);
			HitTime = 0.f;
			HitLength = Hit->GetPlayLength();
			Owner->PendingHitReact = nullptr;
		}

		if (const ACharacter* Character = Cast<ACharacter>(InAnimInstance->TryGetPawnOwner()))
		{
			const FVector Velocity = Character->GetVelocity();
			NewState.Speed = Velocity.Size2D();
			NewState.VerticalSpeed = Velocity.Z;
			NewState.Direction = NewState.Speed > 5.f
				? FMath::FindDeltaAngleDegrees(Character->GetActorRotation().Yaw, Velocity.Rotation().Yaw)
				: 0.f;
			NewState.bCrouched = Character->bIsCrouched;
			if (const UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
			{
				NewState.bInAir = Movement->IsFalling();
			}
			// Inclinación de la mirada respecto al cuerpo (-90 abajo, +90 arriba).
			NewState.AimPitch = FRotator::NormalizeAxis(Character->GetBaseAimRotation().Pitch);

			if (const IZSCAnimatedPawn* Animated = Cast<IZSCAnimatedPawn>(Character))
			{
				NewState.bWeaponUp = Animated->IsWeaponRaisedForAnim();
				NewState.bDead = Animated->IsDeadForAnim();
				NewState.bDeathFront = Animated->DiedFromFrontForAnim();
			}
		}

		// Al morir se elige la animación de caída (de frente o de espaldas) una sola vez.
		if (NewState.bDead && !State.bDead)
		{
			UAnimSequenceBase* DeathAnim = NewState.bDeathFront ? Owner->DeathFront : Owner->DeathBack;
			DeathNode.SetSequence(DeathAnim);
			DeathTime = 0.f;
			DeathLength = DeathAnim ? DeathAnim->GetPlayLength() : 0.f;
		}

		State = NewState;
	}

	virtual void Update(float DeltaSeconds) override
	{
		// --- Elegir el estado de la parte inferior ---
		if (State.bInAir)
		{
			if (!bWasInAir)
			{
				AirTime = 0.f;
				bJumped = State.VerticalSpeed > 10.f; // salto (no simple caída desde un borde)
			}
			AirTime += DeltaSeconds;
		}
		bWasInAir = State.bInAir;

		int32 TargetState = Loco_Stand;
		float BlendTime = 0.2f;
		if (State.bDead)
		{
			TargetState = Loco_Death;
			BlendTime = 0.15f;
			DeathTime += DeltaSeconds;
		}
		else if (State.bInAir)
		{
			TargetState = (bJumped && AirTime < JumpStartLength * 0.85f) ? Loco_JumpStart : Loco_Fall;
			BlendTime = 0.15f;
		}
		else if (State.bCrouched)
		{
			TargetState = Loco_Crouch;
		}

		// Transición suave entre estados (pesos lineales que suman 1).
		const float Step = DeltaSeconds / BlendTime;
		for (int32 Index = 0; Index < Loco_Num; ++Index)
		{
			StateWeights[Index] = FMath::FInterpConstantTo(StateWeights[Index], Index == TargetState ? 1.f : 0.f, Step, 1.f);
			LocoBlend.DesiredAlphas[Index] = StateWeights[Index];
		}

		// --- Parámetros de cada reproductor ---
		StandNode.SetPosition(FVector(State.Direction, State.Speed, 0.f));
		CrouchNode.SetPosition(FVector(State.Direction, FMath::Min(State.Speed, CrouchAnimSpeed), 0.f));
		// Más rápido que la animación: se acelera para que los pies no patinen.
		CrouchNode.SetPlayRate(FMath::Max(1.f, State.Speed / CrouchAnimSpeed));
		// Los evaluadores repiten la animación: un tiempo igual a la duración volvería al
		// fotograma 0, así que se limita justo antes del final.
		JumpStartNode.SetExplicitTime(ClampToEnd(AirTime, JumpStartLength));
		// Se queda en el último fotograma (tendido en el suelo).
		DeathNode.SetExplicitTime(ClampToEnd(DeathTime, DeathLength));

		// --- Torso: subir el arma al apuntar/disparar o mientras suena una animación de torso ---
		UpperBodyAlpha = FMath::FInterpTo(UpperBodyAlpha, (State.bWeaponUp && !State.bDead) ? 1.f : 0.f, DeltaSeconds, 10.f);
		const float SlotWeight = GetSlotMontageGlobalWeight(UZSCAnimInstance::UpperBodySlotName);
		UpperBodyBlend.BlendWeights[0] = State.bDead ? 0.f : FMath::Max(UpperBodyAlpha, SlotWeight);

		AimOffsetNode.SetPosition(FVector(0.f, FMath::Clamp(State.AimPitch / 90.f, -1.f, 1.f), 0.f));
		AimAdditive.Alpha = State.bDead ? 0.f : 1.f;

		// --- Reacción a golpe: entra en 0,05 s y sale en los últimos 0,2 s ---
		float HitAlpha = 0.f;
		if (HitTime < HitLength && !State.bDead)
		{
			HitTime += DeltaSeconds;
			const float In = FMath::Clamp(HitTime / 0.05f, 0.f, 1.f);
			const float Out = FMath::Clamp((HitLength - HitTime) / 0.2f, 0.f, 1.f);
			HitAlpha = FMath::Min(In, Out);
		}
		HitNode.SetExplicitTime(ClampToEnd(HitTime, HitLength));
		HitAdditive.Alpha = HitAlpha;
	}

private:
	static float ClampToEnd(float Time, float Length)
	{
		return FMath::Clamp(Time, 0.f, FMath::Max(0.f, Length - 0.02f));
	}

	int32 WeaponAnimsVersion = 0;

	// Nodos del grafo (orden: hojas primero).
	FAnimNode_BlendSpacePlayer_Standalone StandNode;
	FAnimNode_BlendSpacePlayer_Standalone CrouchNode;
	FAnimNode_SequenceEvaluator_Standalone JumpStartNode;
	FAnimNode_SequencePlayer_Standalone FallNode;
	FAnimNode_SequenceEvaluator_Standalone DeathNode;
	FAnimNode_MultiWayBlend LocoBlend;

	FAnimNode_SequencePlayer_Standalone AimPoseNode;
	FAnimNode_BlendSpacePlayer_Standalone AimOffsetNode;
	FZSCAnimNode_Additive AimAdditive;
	FAnimNode_Slot UpperBodySlot;

	FAnimNode_LayeredBoneBlend UpperBodyBlend;
	FAnimNode_SequenceEvaluator_Standalone HitNode;
	FZSCAnimNode_Additive HitAdditive;
	FAnimNode_Slot FullBodySlot;

	// Estado
	FZSCAnimCharacterState State;
	float StateWeights[Loco_Num] = {};
	float UpperBodyAlpha = 0.f;
	float AirTime = 0.f;
	float DeathTime = 0.f;
	float JumpStartLength = 0.f;
	float DeathLength = 0.f;
	float HitTime = 0.f;
	float HitLength = 0.f;
	float CrouchAnimSpeed = 100.f;
	bool bWasInAir = false;
	bool bJumped = false;
};

UZSCAnimInstance::UZSCAnimInstance()
{
	// Animaciones del maniquí de Epic incluidas en el proyecto (plantillas de UE 5).
	static ConstructorHelpers::FObjectFinder<UBlendSpace> StandBS(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/BS_Idle_Walk_Run.BS_Idle_Walk_Run"));
	static ConstructorHelpers::FObjectFinder<UBlendSpace> CrouchBS(TEXT("/Game/Characters/Mannequins/Anims/Crouch/BS_MM_CrouchStrafe.BS_MM_CrouchStrafe"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> Jump(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Jump.MM_Jump"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> Fall(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Fall_Loop.MM_Fall_Loop"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> DeathF(TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01.MM_Death_Front_01"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> DeathB(TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Back_01.MM_Death_Back_01"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> Aim(TEXT("/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS.MF_Rifle_Idle_ADS"));
	static ConstructorHelpers::FObjectFinder<UBlendSpace> AO(TEXT("/Game/Characters/Mannequins/Anims/Rifle/AIM/AO_Rifle.AO_Rifle"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> Fire(TEXT("/Game/Characters/Mannequins/Anims/Rifle/MM_Rifle_Fire.MM_Rifle_Fire"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> Reload(TEXT("/Game/Characters/Mannequins/Anims/Rifle/MM_Rifle_Reload.MM_Rifle_Reload"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> HitF(TEXT("/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Front_Lgt_01.MM_HitReact_Front_Lgt_01"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> HitB(TEXT("/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Back_Med_01.MM_HitReact_Back_Med_01"));

	StandLocomotion = StandBS.Object;
	CrouchLocomotion = CrouchBS.Object;
	JumpStart = Jump.Object;
	FallLoop = Fall.Object;
	DeathFront = DeathF.Object;
	DeathBack = DeathB.Object;
	AimPose = Aim.Object;
	AimOffset = AO.Object;
	FireAnim = Fire.Object;
	ReloadAnim = Reload.Object;
	HitReactFront = HitF.Object;
	HitReactBack = HitB.Object;
}

FAnimInstanceProxy* UZSCAnimInstance::CreateAnimInstanceProxy()
{
	return new FZSCAnimInstanceProxy(this);
}

void UZSCAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	// Aviso temprano si falta algún recurso (asset movido o borrado).
	const UObject* Required[] = { StandLocomotion, CrouchLocomotion, JumpStart, FallLoop, DeathFront, DeathBack,
		AimPose, AimOffset, FireAnim, ReloadAnim, HitReactFront, HitReactBack };
	for (const UObject* Asset : Required)
	{
		if (!Asset)
		{
			UE_LOG(LogZSC, Warning, TEXT("%s: falta una animación asignada."), *GetNameSafe(this));
			break;
		}
	}
}

void UZSCAnimInstance::PlayFire()
{
	if (FireAnim)
	{
		PlaySlotAnimationAsDynamicMontage(FireAnim, UpperBodySlotName, 0.05f, 0.15f);
	}
}

float UZSCAnimInstance::PlayReload()
{
	if (!ReloadAnim)
	{
		return 0.f;
	}
	const UAnimMontage* Montage = PlaySlotAnimationAsDynamicMontage(ReloadAnim, UpperBodySlotName, 0.2f, 0.25f);
	return Montage ? Montage->GetPlayLength() : 0.f;
}

float UZSCAnimInstance::PlayUpperBody(UAnimSequenceBase* Anim, float PlayRate)
{
	if (!Anim || PlayRate <= 0.f)
	{
		return 0.f;
	}
	const UAnimMontage* Montage = PlaySlotAnimationAsDynamicMontage(Anim, UpperBodySlotName, 0.1f, 0.15f, PlayRate);
	return Montage ? Montage->GetPlayLength() / PlayRate : 0.f;
}

void UZSCAnimInstance::SetWeaponAnims(UAnimSequenceBase* InAimPose, UBlendSpace* InAimOffset, UAnimSequenceBase* InFire, UAnimSequenceBase* InReload)
{
	if (InAimPose) { AimPose = InAimPose; }
	if (InAimOffset) { AimOffset = InAimOffset; }
	if (InFire) { FireAnim = InFire; }
	if (InReload) { ReloadAnim = InReload; }
	++WeaponAnimsVersion;
}

float UZSCAnimInstance::PlayFullBody(UAnimSequenceBase* Anim, float PlayRate)
{
	if (!Anim || PlayRate <= 0.f)
	{
		return 0.f;
	}
	const UAnimMontage* Montage = PlaySlotAnimationAsDynamicMontage(Anim, FullBodySlotName, 0.15f, 0.2f, PlayRate);
	return Montage ? Montage->GetPlayLength() / PlayRate : 0.f;
}

void UZSCAnimInstance::PlayHitReact(bool bFromFront)
{
	// Se aplica en el grafo como capa aditiva (ver proxy), no como montaje.
	PendingHitReact = bFromFront ? HitReactFront : HitReactBack;
}
