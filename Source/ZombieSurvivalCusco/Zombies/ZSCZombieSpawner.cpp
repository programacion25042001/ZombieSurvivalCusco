// Zombie Survival Cusco - punto de aparición de zombis.

#include "ZSCZombieSpawner.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCZombie.h"
#include "Components/BillboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "TimerManager.h"

AZSCZombieSpawner::AZSCZombieSpawner()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));

#if WITH_EDITORONLY_DATA
	Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Icono"));
	if (Sprite)
	{
		Sprite->SetupAttachment(RootComponent);
	}
#endif

	ZombieClass = AZSCZombie::StaticClass();
	TypeWeights = {
		{ EZSCZombieType::Walker, 5.f },
		{ EZSCZombieType::Runner, 2.f },
		{ EZSCZombieType::Tank, 1.f },
		{ EZSCZombieType::Screamer, 1.f },
	};
}

void AZSCZombieSpawner::BeginPlay()
{
	Super::BeginPlay();

	// La primera tanda se intenta cada segundo durante 30 s: la malla de
	// navegación generada al cargar puede no estar lista en el primer fotograma.
	PendingInitial = FMath::Min(InitialCount, MaxAlive);
	InitialAttemptsLeft = 30;
	GetWorldTimerManager().SetTimer(InitialTimer, this, &AZSCZombieSpawner::InitialSpawnTick, 1.f, true, 0.5f);
}

void AZSCZombieSpawner::InitialSpawnTick()
{
	while (PendingInitial > 0 && SpawnZombie(PickType()))
	{
		--PendingInitial;
	}
	if (PendingInitial > 0 && --InitialAttemptsLeft > 0)
	{
		return; // reintentar en el siguiente segundo
	}

	GetWorldTimerManager().ClearTimer(InitialTimer);
	UE_LOG(LogZSC, Log, TEXT("%s: %d zombi(s) iniciales."), *GetNameSafe(this), Alive.Num());
	if (RespawnInterval > 0.f)
	{
		GetWorldTimerManager().SetTimer(RespawnTimer, this, &AZSCZombieSpawner::SpawnTick, RespawnInterval, true);
	}
}

void AZSCZombieSpawner::SpawnTick()
{
	if (Alive.Num() < MaxAlive)
	{
		SpawnZombie(PickType());
	}
}

EZSCZombieType AZSCZombieSpawner::PickType() const
{
	float Total = 0.f;
	for (const FZSCZombieSpawnWeight& Entry : TypeWeights)
	{
		Total += FMath::Max(0.f, Entry.Weight);
	}
	if (Total <= 0.f)
	{
		return EZSCZombieType::Walker;
	}
	float Roll = FMath::FRandRange(0.f, Total);
	for (const FZSCZombieSpawnWeight& Entry : TypeWeights)
	{
		Roll -= FMath::Max(0.f, Entry.Weight);
		if (Roll <= 0.f)
		{
			return Entry.Type;
		}
	}
	return TypeWeights.Last().Type;
}

bool AZSCZombieSpawner::FindSpawnLocation(FVector& OutLocation) const
{
	const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Nav)
	{
		UE_LOG(LogZSC, Log, TEXT("%s: aún no hay sistema de navegación."), *GetNameSafe(this));
		return false;
	}

	// Varios intentos: punto alcanzable en la malla de navegación y lejos de los jugadores.
	for (int32 Attempt = 0; Attempt < 10; ++Attempt)
	{
		FNavLocation Point;
		if (!Nav->GetRandomReachablePointInRadius(GetActorLocation(), SpawnRadius, Point))
		{
			continue;
		}
		bool bTooClose = false;
		for (int32 PlayerIndex = 0; PlayerIndex < UGameplayStatics::GetNumPlayerControllers(this); ++PlayerIndex)
		{
			const APawn* Player = UGameplayStatics::GetPlayerPawn(this, PlayerIndex);
			if (Player && FVector::Dist2D(Player->GetActorLocation(), Point.Location) < MinDistanceToPlayers)
			{
				bTooClose = true;
				break;
			}
		}
		if (!bTooClose)
		{
			OutLocation = Point.Location;
			return true;
		}
	}
	return false;
}

AZSCZombie* AZSCZombieSpawner::SpawnZombie(EZSCZombieType Type)
{
	UClass* Class = ZombieClass ? ZombieClass.Get() : AZSCZombie::StaticClass();
	FVector Location;
	if (!FindSpawnLocation(Location))
	{
		UE_LOG(LogZSC, Log, TEXT("%s: sin punto de aparición válido (malla de navegación o jugadores cerca)."), *GetNameSafe(this));
		return nullptr;
	}

	// La cápsula se coloca sobre el suelo según el tamaño del tipo.
	const float HalfHeight = Class->GetDefaultObject<AZSCZombie>()->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()
		* FZSCZombieStats::ForType(Type).Scale;
	const FRotator Rotation(0.f, FMath::FRandRange(-180.f, 180.f), 0.f);
	const FTransform SpawnTransform(Rotation, Location + FVector(0.f, 0.f, HalfHeight + 5.f));

	AZSCZombie* Zombie = GetWorld()->SpawnActorDeferred<AZSCZombie>(Class, SpawnTransform, this, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
	if (!Zombie)
	{
		UE_LOG(LogZSC, Log, TEXT("%s: no se pudo crear el zombi en %s."), *GetNameSafe(this), *Location.ToString());
		return nullptr;
	}
	Zombie->SetZombieType(Type);
	UGameplayStatics::FinishSpawningActor(Zombie, SpawnTransform);
	if (!IsValid(Zombie))
	{
		UE_LOG(LogZSC, Log, TEXT("%s: el zombi se destruyó al aparecer (colisión) en %s."), *GetNameSafe(this), *Location.ToString());
		return nullptr;
	}

	Zombie->OnZombieDied.AddDynamic(this, &AZSCZombieSpawner::HandleZombieDied);
	Alive.Add(Zombie);
	return Zombie;
}

void AZSCZombieSpawner::HandleZombieDied(AZSCZombie* Zombie)
{
	Alive.Remove(Zombie);
}
