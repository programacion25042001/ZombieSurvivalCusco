// Zombie Survival Cusco - IA de los zombis.

#include "ZSCZombieAIController.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCCharacter.h"
#include "ZSCZombie.h"
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISenseConfig_Sight.h"

AZSCZombieAIController::AZSCZombieAIController()
{
	PrimaryActorTick.bCanEverTick = true;

	UAIPerceptionComponent* Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Percepcion"));
	SetPerceptionComponent(*Perception);

	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("Vista"));
	SightConfig->SightRadius = 1500.f;
	SightConfig->LoseSightRadius = 1900.f;
	SightConfig->PeripheralVisionAngleDegrees = 70.f;
	SightConfig->AutoSuccessRangeFromLastSeenLocation = 300.f;
	SightConfig->SetMaxAge(5.f);
	// Los jugadores no tienen equipo: se detecta todo y se filtra en IsValidTarget.
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;

	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("Oido"));
	HearingConfig->HearingRange = HearingRange;
	HearingConfig->SetMaxAge(3.f);
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = true;

	Perception->ConfigureSense(*SightConfig);
	Perception->ConfigureSense(*HearingConfig);
	Perception->SetDominantSense(UAISense_Sight::StaticClass());
}

void AZSCZombieAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (const AZSCZombie* Zombie = Cast<AZSCZombie>(InPawn))
	{
		// Alcance de vista según el tipo de zombi.
		SightConfig->SightRadius = Zombie->GetStats().SightRadius;
		SightConfig->LoseSightRadius = Zombie->GetStats().SightRadius + 400.f;
		HearingConfig->HearingRange = HearingRange;
		GetPerceptionComponent()->ConfigureSense(*SightConfig);
		GetPerceptionComponent()->ConfigureSense(*HearingConfig);
	}
	GetPerceptionComponent()->OnTargetPerceptionUpdated.AddUniqueDynamic(this, &AZSCZombieAIController::HandlePerceptionUpdated);

	HomeLocation = InPawn->GetActorLocation();
	NextPatrolMoveTime = GetWorld()->GetTimeSeconds() + FMath::FRandRange(0.f, 2.f);
	// Repartir los "pensamientos" de los zombis en el tiempo.
	ThinkAccumulator = FMath::FRandRange(0.f, DecisionInterval);
	SetState(EZSCZombieState::Patrol);
}

void AZSCZombieAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AZSCZombie* Zombie = GetPawn<AZSCZombie>();
	if (!Zombie || State == EZSCZombieState::Dead)
	{
		return;
	}

	// Al atacar (quieto) gira hacia el objetivo cada fotograma.
	if (State == EZSCZombieState::Attack && Target.IsValid())
	{
		Zombie->FaceLocation(Target->GetActorLocation(), DeltaSeconds);
	}

	ThinkAccumulator += DeltaSeconds;
	if (ThinkAccumulator >= DecisionInterval)
	{
		ThinkAccumulator = 0.f;
		Think();
	}
}

bool AZSCZombieAIController::IsValidTarget(const AActor* Actor)
{
	const AZSCCharacter* Player = Cast<AZSCCharacter>(Actor);
	return IsValid(Player) && !Player->IsDead() && Player->GetController() != nullptr;
}

float AZSCZombieAIController::GapTo(const AActor* Other) const
{
	const APawn* MyPawn = GetPawn();
	if (!MyPawn || !Other)
	{
		return TNumericLimits<float>::Max();
	}
	float OtherRadius = 0.f, OtherHalfHeight = 0.f;
	Other->GetSimpleCollisionCylinder(OtherRadius, OtherHalfHeight);
	float MyRadius = 0.f, MyHalfHeight = 0.f;
	MyPawn->GetSimpleCollisionCylinder(MyRadius, MyHalfHeight);
	return FVector::Dist2D(MyPawn->GetActorLocation(), Other->GetActorLocation()) - MyRadius - OtherRadius;
}

APawn* AZSCZombieAIController::PickVisibleTarget(bool& bOutCurrentTargetVisible) const
{
	bOutCurrentTargetVisible = false;
	TArray<AActor*> Seen;
	if (const UAIPerceptionComponent* Perception = PerceptionComponent.Get())
	{
		Perception->GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), Seen);
	}

	APawn* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	for (AActor* Actor : Seen)
	{
		if (!IsValidTarget(Actor))
		{
			continue;
		}
		float Score = GapTo(Actor);
		if (Actor == Target.Get())
		{
			bOutCurrentTargetVisible = true;
			Score *= 0.7f; // preferencia por el objetivo actual
		}
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Cast<APawn>(Actor);
		}
	}
	return Best;
}

void AZSCZombieAIController::Think()
{
	AZSCZombie* Zombie = GetPawn<AZSCZombie>();
	if (!Zombie || Zombie->IsDead())
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();

	// 1. Abandonar objetivos que ya no están disponibles (muertos, eliminados o sin jugador).
	if (Target.IsValid() || !Target.IsExplicitlyNull())
	{
		if (!IsValidTarget(Target.Get()))
		{
			UE_LOG(LogZSC, Log, TEXT("%s: su objetivo ya no está disponible."), *GetNameSafe(Zombie));
			ClearTarget();
			StartPatrol();
		}
	}

	// 2. Elegir objetivo entre los jugadores visibles.
	bool bTargetVisible = false;
	APawn* Visible = PickVisibleTarget(bTargetVisible);
	if (Visible && Visible != Target.Get())
	{
		const bool bFirstSighting = !Target.IsValid();
		SetTarget(Visible, bFirstSighting ? TEXT("lo ve") : TEXT("cambia al jugador más cercano"));
		bTargetVisible = true;
		if (bFirstSighting && Zombie->GetZombieType() == EZSCZombieType::Screamer && Now >= NextScreamTime)
		{
			Scream();
		}
	}
	if (Target.IsValid() && bTargetVisible)
	{
		LastSeenTime = Now;
		LastKnownLocation = Target->GetActorLocation();
	}

	// 3. Perder de vista: tras LoseSightTime sin verlo, ir a su última posición conocida.
	if (Target.IsValid() && !bTargetVisible && Now - LastSeenTime > Zombie->GetStats().LoseSightTime)
	{
		UE_LOG(LogZSC, Log, TEXT("%s: pierde de vista a %s."), *GetNameSafe(Zombie), *GetNameSafe(Target.Get()));
		const FVector Last = LastKnownLocation;
		ClearTarget();
		StartInvestigate(Last, TEXT("última posición conocida"));
	}

	// 4. Actuar (no mientras suena un ataque o un grito).
	if (Zombie->IsBusy())
	{
		return;
	}

	switch (State)
	{
	case EZSCZombieState::Chase:
	case EZSCZombieState::Attack:
	{
		if (!Target.IsValid())
		{
			StartPatrol();
			break;
		}
		const float Gap = GapTo(Target.Get());
		const float Range = Zombie->GetStats().AttackRange;
		if (State == EZSCZombieState::Chase && Gap <= Range)
		{
			StopMovement();
			MovingToActor.Reset();
			SetState(EZSCZombieState::Attack);
		}
		else if (State == EZSCZombieState::Attack && Gap > Range * 1.3f)
		{
			SetState(EZSCZombieState::Chase);
		}

		if (State == EZSCZombieState::Attack)
		{
			// Ataca solo si ya lo tiene más o menos de frente.
			const FVector ToTarget = (Target->GetActorLocation() - Zombie->GetActorLocation()).GetSafeNormal2D();
			if (FVector::DotProduct(ToTarget, Zombie->GetActorForwardVector()) > 0.8f && Zombie->TryAttack(Target.Get()))
			{
				UE_LOG(LogZSC, Log, TEXT("%s: ataca a %s."), *GetNameSafe(Zombie), *GetNameSafe(Target.Get()));
			}
		}
		else
		{
			ChaseTarget();
		}
		break;
	}

	case EZSCZombieState::Investigate:
		if (GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			if (InvestigateUntil == 0.0)
			{
				InvestigateUntil = Now + InvestigateWaitTime; // llegó: buscar un rato
			}
			else if (Now >= InvestigateUntil)
			{
				StartPatrol();
			}
		}
		break;

	case EZSCZombieState::Patrol:
		if (GetMoveStatus() == EPathFollowingStatus::Idle && Now >= NextPatrolMoveTime)
		{
			FNavLocation Point;
			const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
			if (Nav && Nav->GetRandomReachablePointInRadius(HomeLocation, PatrolRadius, Point))
			{
				MoveToLocation(Point.Location, 50.f);
			}
			NextPatrolMoveTime = Now + FMath::FRandRange(PatrolWaitRange.X, PatrolWaitRange.Y);
		}
		break;

	case EZSCZombieState::Dead:
		break;
	}
}

void AZSCZombieAIController::ChaseTarget()
{
	APawn* Goal = Target.Get();
	if (!Goal)
	{
		return;
	}
	// Repetir la orden solo si cambió el objetivo o el movimiento terminó (ahorra búsquedas de ruta).
	if (MovingToActor.Get() != Goal || GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		const AZSCZombie* Zombie = GetPawn<AZSCZombie>();
		const float Acceptance = Zombie ? Zombie->GetStats().AttackRange * 0.5f : 40.f;
		const EPathFollowingRequestResult::Type Result = MoveToActor(Goal, Acceptance, true, true, false);
		MovingToActor = Goal;
		if (Result == EPathFollowingRequestResult::Failed)
		{
			UE_LOG(LogZSC, Verbose, TEXT("%s: no hay ruta hasta %s."), *GetNameSafe(GetPawn()), *GetNameSafe(Goal));
		}
	}
}

void AZSCZombieAIController::SetTarget(APawn* NewTarget, const TCHAR* Reason)
{
	Target = NewTarget;
	LastSeenTime = GetWorld()->GetTimeSeconds();
	LastKnownLocation = NewTarget->GetActorLocation();
	InvestigateUntil = 0.0;
	UE_LOG(LogZSC, Log, TEXT("%s: persigue a %s (%s)."), *GetNameSafe(GetPawn()), *GetNameSafe(NewTarget), Reason);
	SetState(EZSCZombieState::Chase);
	ChaseTarget();
}

void AZSCZombieAIController::ClearTarget()
{
	Target.Reset();
	MovingToActor.Reset();
	StopMovement();
}

void AZSCZombieAIController::StartPatrol()
{
	SetState(EZSCZombieState::Patrol);
	NextPatrolMoveTime = GetWorld()->GetTimeSeconds() + FMath::FRandRange(PatrolWaitRange.X, PatrolWaitRange.Y);
}

void AZSCZombieAIController::StartInvestigate(const FVector& Location, const TCHAR* Reason)
{
	SetState(EZSCZombieState::Investigate);
	InvestigateUntil = 0.0;
	MovingToActor.Reset();
	MoveToLocation(Location, 80.f);
	UE_LOG(LogZSC, Log, TEXT("%s: investiga (%s)."), *GetNameSafe(GetPawn()), Reason);
}

void AZSCZombieAIController::SetState(EZSCZombieState NewState)
{
	State = NewState;
	if (AZSCZombie* Zombie = GetPawn<AZSCZombie>())
	{
		Zombie->SetChasing(State == EZSCZombieState::Chase || State == EZSCZombieState::Attack);
	}
}

void AZSCZombieAIController::HandlePerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (State == EZSCZombieState::Dead || Target.IsValid() || !Stimulus.WasSuccessfullySensed())
	{
		return;
	}
	// Ruidos (disparos, carreras, gritos): ir a ver qué pasa si no persigue a nadie.
	if (Stimulus.Type == UAISense::GetSenseID<UAISense_Hearing>())
	{
		const FString Tag = Stimulus.Tag.IsNone() ? TEXT("ruido") : Stimulus.Tag.ToString();
		StartInvestigate(Stimulus.StimulusLocation, *FString::Printf(TEXT("oye: %s"), *Tag));
	}
}

void AZSCZombieAIController::OnDamagedBy(APawn* InstigatorPawn)
{
	if (State != EZSCZombieState::Dead && !Target.IsValid() && IsValidTarget(InstigatorPawn))
	{
		SetTarget(InstigatorPawn, TEXT("le hizo daño"));
	}
}

void AZSCZombieAIController::AlertToTarget(APawn* NewTarget)
{
	if (State != EZSCZombieState::Dead && !Target.IsValid() && IsValidTarget(NewTarget))
	{
		SetTarget(NewTarget, TEXT("alertado por un grito"));
	}
}

void AZSCZombieAIController::Scream()
{
	AZSCZombie* Zombie = GetPawn<AZSCZombie>();
	if (!Zombie || !Target.IsValid())
	{
		return;
	}
	NextScreamTime = GetWorld()->GetTimeSeconds() + ScreamCooldown;
	StopMovement();
	MovingToActor.Reset();
	Zombie->PlayScream();

	int32 Alerted = 0;
	for (TActorIterator<AZSCZombie> It(GetWorld()); It; ++It)
	{
		AZSCZombie* Other = *It;
		if (Other == Zombie || Other->IsDead() || FVector::Dist(Other->GetActorLocation(), Zombie->GetActorLocation()) > ScreamRadius)
		{
			continue;
		}
		if (AZSCZombieAIController* OtherAI = Cast<AZSCZombieAIController>(Other->GetController()))
		{
			if (!OtherAI->GetTargetPawn())
			{
				OtherAI->AlertToTarget(Target.Get());
				++Alerted;
			}
		}
	}
	UE_LOG(LogZSC, Log, TEXT("%s: GRITA y alerta a %d zombi(s)."), *GetNameSafe(Zombie), Alerted);
}

void AZSCZombieAIController::OnZombieDied()
{
	SetState(EZSCZombieState::Dead);
	ClearTarget();
	ClearFocus(EAIFocusPriority::Gameplay);
	SetActorTickEnabled(false);
}
