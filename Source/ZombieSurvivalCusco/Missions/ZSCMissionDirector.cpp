// Zombie Survival Cusco - director de misiones (Fase 9).

#include "ZSCMissionDirector.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCMissionMarker.h"
#include "ZSCSurvivor.h"
#include "ZSCAudioSubsystem.h"
#include "ZSCCharacter.h"
#include "ZSCInventoryComponent.h"
#include "ZSCZombie.h"
#include "ZSCZombieSpawner.h"
#include "ZSCZombieAIController.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

TWeakObjectPtr<AZSCMissionDirector> AZSCMissionDirector::Instance;

namespace
{
	FZSCObjective MakeObjective(EZSCObjectiveType Type, const TCHAR* Description, FName Target, int32 Count = 1)
	{
		FZSCObjective Objective;
		Objective.Type = Type;
		Objective.Description = Description;
		Objective.Target = Target;
		Objective.Count = Count;
		return Objective;
	}
}

AZSCMissionDirector::AZSCMissionDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
}

TArray<FZSCMission> AZSCMissionDirector::MakeCuscoCampaign()
{
	TArray<FZSCMission> Campaign;

	{
		FZSCMission& M = Campaign.AddDefaulted_GetRef();
		M.Title = TEXT("Medicinas para el refugio");
		M.Briefing = TEXT("La Catedral es el refugio de los sobrevivientes, pero no quedan medicinas. Id a la Botica de la Av. El Sol.");
		M.Checkpoint = TEXT("Plaza");
		M.Objectives.Add(MakeObjective(EZSCObjectiveType::Reach, TEXT("Llega a la Botica de la Av. El Sol"), TEXT("Botica")));
		M.Objectives.Add(MakeObjective(EZSCObjectiveType::Interact, TEXT("Busca medicinas en los estantes"), TEXT("Medicinas"), 2));
		FZSCObjective Back = MakeObjective(EZSCObjectiveType::Reach, TEXT("Volved al refugio de la Catedral"), TEXT("Refugio"));
		Back.bAllPlayers = true;
		M.Objectives.Add(Back);
		M.RewardItem = EZSCItemType::Medkit;
		M.RewardCount = 1;
	}
	{
		FZSCMission& M = Campaign.AddDefaulted_GetRef();
		M.Title = TEXT("Provisiones del mercado");
		M.Briefing = TEXT("El refugio necesita comida y agua. El mercado al final de la calle Mantas aún tiene provisiones.");
		M.Checkpoint = TEXT("Refugio");
		FZSCObjective Food = MakeObjective(EZSCObjectiveType::Deliver, TEXT("Entrega comida en la despensa del refugio"), TEXT("Despensa"), 3);
		Food.Item = EZSCItemType::Food;
		M.Objectives.Add(Food);
		FZSCObjective Water = MakeObjective(EZSCObjectiveType::Deliver, TEXT("Entrega agua en la despensa del refugio"), TEXT("Despensa"), 2);
		Water.Item = EZSCItemType::Water;
		M.Objectives.Add(Water);
		M.RewardItem = EZSCItemType::Bandage;
		M.RewardCount = 2;
	}
	{
		FZSCMission& M = Campaign.AddDefaulted_GetRef();
		M.Title = TEXT("Combustible para el generador");
		M.Briefing = TEXT("Sin electricidad el refugio queda a oscuras. En el almacén de la calle Espaderos hay combustible, pero está infestado.");
		M.Checkpoint = TEXT("Refugio");
		M.Objectives.Add(MakeObjective(EZSCObjectiveType::Reach, TEXT("Llega al almacén de la calle Espaderos"), TEXT("Almacen")));
		M.Objectives.Add(MakeObjective(EZSCObjectiveType::Kill, TEXT("Despeja la zona: elimina zombis"), NAME_None, 5));
		FZSCObjective Fuel = MakeObjective(EZSCObjectiveType::Deliver, TEXT("Lleva combustible al generador del refugio"), TEXT("Generador"), 2);
		Fuel.Item = EZSCItemType::Fuel;
		M.Objectives.Add(Fuel);
		M.RewardItem = EZSCItemType::Food;
		M.RewardCount = 1;
	}
	{
		FZSCMission& M = Campaign.AddDefaulted_GetRef();
		M.Title = TEXT("Sobreviviente en Hatun Rumiyoq");
		M.Briefing = TEXT("Por la radio, una mujer pide ayuda desde la calle Hatun Rumiyoq, junto a los muros incas.");
		M.Checkpoint = TEXT("Refugio");
		FZSCObjective Escort = MakeObjective(EZSCObjectiveType::Escort, TEXT("Lleva a Rosa al refugio de la Catedral"), TEXT("Refugio"));
		Escort.Survivor = TEXT("Rosa");
		M.Objectives.Add(Escort);
		M.RewardItem = EZSCItemType::Medkit;
		M.RewardCount = 1;
	}
	{
		FZSCMission& M = Campaign.AddDefaulted_GetRef();
		M.Title = TEXT("Defender el refugio");
		M.Briefing = TEXT("Los disparos han atraído a una horda desde la Plaza de Armas. Defended el atrio de la Catedral.");
		M.Checkpoint = TEXT("Refugio");
		FZSCObjective Defend = MakeObjective(EZSCObjectiveType::Defend, TEXT("Defiende el atrio de la Catedral"), TEXT("Atrio"), 6);
		Defend.Duration = 90.f;
		M.Objectives.Add(Defend);
		M.RewardItem = EZSCItemType::Bandage;
		M.RewardCount = 2;
	}
	{
		FZSCMission& M = Campaign.AddDefaulted_GetRef();
		M.Title = TEXT("El origen de la epidemia");
		M.Briefing = TEXT("Rosa cuenta que los primeros enfermos venían de Sacsayhuamán. Buscad pistas por la ciudad.");
		M.Checkpoint = TEXT("Refugio");
		M.Objectives.Add(MakeObjective(EZSCObjectiveType::Interact, TEXT("Investiga las pistas (mercado, mirador, Sacsayhuamán)"), TEXT("Pista"), 3));
		M.RewardItem = EZSCItemType::Medkit;
		M.RewardCount = 1;
	}
	{
		FZSCMission& M = Campaign.AddDefaulted_GetRef();
		M.Title = TEXT("Evacuación en Sacsayhuamán");
		M.Briefing = TEXT("La radio confirma un punto de evacuación en Sacsayhuamán. Subid todos a la terraza superior y resistid hasta el rescate.");
		M.Checkpoint = TEXT("Explanada");
		FZSCObjective Climb = MakeObjective(EZSCObjectiveType::Reach, TEXT("Subid todos a la terraza superior de Sacsayhuamán"), TEXT("Evacuacion"));
		Climb.bAllPlayers = true;
		M.Objectives.Add(Climb);
		FZSCObjective Hold = MakeObjective(EZSCObjectiveType::Defend, TEXT("Resistid hasta que llegue el rescate"), TEXT("Evacuacion"), 7);
		Hold.Duration = 75.f;
		M.Objectives.Add(Hold);
	}
	return Campaign;
}

AZSCMissionDirector* AZSCMissionDirector::Get(const UObject* WorldContext)
{
	AZSCMissionDirector* Director = Instance.Get();
	return Director && WorldContext && Director->GetWorld() == WorldContext->GetWorld() ? Director : nullptr;
}

void AZSCMissionDirector::BeginPlay()
{
	Super::BeginPlay();
	Instance = this;
	if (Missions.Num() == 0)
	{
		Missions = MakeCuscoCampaign();
	}
	for (TActorIterator<AZSCMissionMarker> It(GetWorld()); It; ++It)
	{
		Markers.Add(*It);
	}
	for (TActorIterator<AZSCSurvivor> It(GetWorld()); It; ++It)
	{
		Survivors.Add(*It);
	}
	ZombieDiedHandle = AZSCZombie::OnAnyZombieDied.AddUObject(this, &AZSCMissionDirector::HandleAnyZombieDied);

	MissionIndex = 0;
	PendingStartTime = GetWorld()->GetTimeSeconds() + 3.f;
	UE_LOG(LogZSC, Log, TEXT("%s: %d misiones, %d marcadores, %d sobrevivientes."), *GetNameSafe(this), Missions.Num(), Markers.Num(), Survivors.Num());
}

void AZSCMissionDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	AZSCZombie::OnAnyZombieDied.Remove(ZombieDiedHandle);
	if (Instance.Get() == this)
	{
		Instance.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

void AZSCMissionDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Now = GetWorld()->GetTimeSeconds();
	if (PendingStartTime > 0.f && Now >= PendingStartTime && !bCampaignComplete)
	{
		PendingStartTime = -1.f;
		StartMission(MissionIndex);
	}
	UpdatePlayers();
	if (GetObjective())
	{
		UpdateObjective(DeltaSeconds);
	}
	UpdateHighlights();
}

// ---------- Flujo de la campaña ----------

void AZSCMissionDirector::StartMission(int32 Index)
{
	if (!Missions.IsValidIndex(Index))
	{
		return;
	}
	MissionIndex = Index;
	const FZSCMission& Mission = Missions[Index];

	// Estado limpio para la misión (también al reiniciarla tras caer todos).
	for (AZSCMissionMarker* Marker : Markers)
	{
		Marker->SetUsed(false);
	}
	for (const FZSCObjective& Objective : Mission.Objectives)
	{
		if (AZSCSurvivor* Survivor = Objective.Type == EZSCObjectiveType::Escort ? FindSurvivor(Objective.Survivor) : nullptr)
		{
			Survivor->ResetToStart();
		}
	}
	// Los jugadores caídos vuelven al punto de control.
	for (int32 PlayerIndex = 0; PlayerIndex < UGameplayStatics::GetNumPlayerControllers(this); ++PlayerIndex)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, PlayerIndex);
		const AZSCCharacter* Player = PC ? Cast<AZSCCharacter>(PC->GetPawn()) : nullptr;
		if (PC && (!Player || Player->IsDead()))
		{
			RespawnPlayer(PC);
		}
	}

	if (const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this)) { Audio->Play2D(this, EZSCSound::MissionNew, 0.8f); }
	ShowBanner(FString::Printf(TEXT("Misión %d/%d: %s"), Index + 1, Missions.Num(), *Mission.Title), Mission.Briefing, 7.f);
	UE_LOG(LogZSC, Log, TEXT("Misión %d: %s"), Index + 1, *Mission.Title);
	StartObjective(0);
}

void AZSCMissionDirector::StartObjective(int32 Index)
{
	ObjectiveIndex = Index;
	Progress = 0;
	ObjectiveTimer = 0.f;
	WaveTimer = 0.f;
	if (const FZSCObjective* Objective = GetObjective())
	{
		UE_LOG(LogZSC, Log, TEXT("  Objetivo %d: %s"), Index + 1, *Objective->Description);
		if (Index > 0)
		{
			NotifyAll(FString::Printf(TEXT("Nuevo objetivo: %s"), *Objective->Description));
		}
	}
}

void AZSCMissionDirector::CompleteObjective()
{
	const FZSCMission& Mission = Missions[MissionIndex];
	UE_LOG(LogZSC, Log, TEXT("  Objetivo %d completado."), ObjectiveIndex + 1);
	if (ObjectiveIndex + 1 < Mission.Objectives.Num())
	{
		StartObjective(ObjectiveIndex + 1);
	}
	else
	{
		CompleteMission();
	}
}

void AZSCMissionDirector::CompleteMission()
{
	if (const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this)) { Audio->Play2D(this, EZSCSound::MissionComplete, 0.9f); }
	const FZSCMission& Mission = Missions[MissionIndex];
	ObjectiveIndex = INDEX_NONE;
	FString Reward;
	if (Mission.RewardCount > 0)
	{
		for (AZSCCharacter* Player : GetAlivePlayers())
		{
			Player->GetInventoryComponent()->AddItem(Mission.RewardItem, Mission.RewardCount);
		}
		Reward = FString::Printf(TEXT("Recompensa: %d %s para cada uno"), Mission.RewardCount, ZSC::GetItemInfo(Mission.RewardItem).Name);
	}
	UE_LOG(LogZSC, Log, TEXT("Misión %d completada: %s"), MissionIndex + 1, *Mission.Title);

	if (MissionIndex + 1 >= Missions.Num())
	{
		bCampaignComplete = true;
		ShowBanner(TEXT("¡EVACUACIÓN COMPLETADA!"), TEXT("Sector 1 (centro histórico) terminado. Continuará en los próximos sectores del Cusco."), 12.f);
		return;
	}
	ShowBanner(FString::Printf(TEXT("MISIÓN COMPLETADA: %s"), *Mission.Title), Reward, MissionGap);
	++MissionIndex;
	PendingStartTime = GetWorld()->GetTimeSeconds() + MissionGap;
}

void AZSCMissionDirector::FailMission()
{
	if (const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this)) { Audio->Play2D(this, EZSCSound::MissionFailed, 0.9f); }
	ObjectiveIndex = INDEX_NONE;
	ShowBanner(TEXT("MISIÓN FALLIDA"), FString::Printf(TEXT("Todo el equipo ha caído. Se reinicia: %s"), *Missions[MissionIndex].Title), 4.f);
	UE_LOG(LogZSC, Log, TEXT("Misión %d fallida: todos los jugadores han caído."), MissionIndex + 1);
	PendingStartTime = GetWorld()->GetTimeSeconds() + 4.f;
}

// ---------- Objetivos ----------

void AZSCMissionDirector::UpdateObjective(float DeltaSeconds)
{
	const FZSCObjective& Objective = *GetObjective();
	const TArray<AZSCCharacter*> Alive = GetAlivePlayers();
	AZSCMissionMarker* Marker = FindMarker(Objective.Target);

	switch (Objective.Type)
	{
	case EZSCObjectiveType::Reach:
	{
		if (!Marker || Alive.Num() == 0)
		{
			return;
		}
		int32 Inside = 0;
		for (const AZSCCharacter* Player : Alive)
		{
			Inside += Marker->IsInside(Player->GetActorLocation()) ? 1 : 0;
		}
		Progress = Inside;
		if (Objective.bAllPlayers ? Inside == Alive.Num() : Inside > 0)
		{
			CompleteObjective();
		}
		break;
	}
	case EZSCObjectiveType::Interact:
	case EZSCObjectiveType::Deliver:
	case EZSCObjectiveType::Kill:
		if (Progress >= Objective.Count)
		{
			CompleteObjective();
		}
		break;
	case EZSCObjectiveType::Escort:
	{
		const AZSCSurvivor* Survivor = FindSurvivor(Objective.Survivor);
		if (Survivor && Marker && Survivor->IsFollowing() && Marker->IsInside(Survivor->GetActorLocation()))
		{
			NotifyAll(FString::Printf(TEXT("%s está a salvo."), *Survivor->GetDisplayName()));
			CompleteObjective();
		}
		break;
	}
	case EZSCObjectiveType::Defend:
	{
		if (!Marker)
		{
			return;
		}
		bool bAnyInside = false;
		for (const AZSCCharacter* Player : Alive)
		{
			bAnyInside |= Marker->IsInside(Player->GetActorLocation());
		}
		if (bAnyInside)
		{
			ObjectiveTimer += DeltaSeconds;
		}

		// Oleadas: un zombi cada WaveSpawnInterval hasta Count a la vez, ya avisado de dónde estáis.
		WaveZombies.RemoveAll([](const TWeakObjectPtr<AZSCZombie>& Zombie) { return !Zombie.IsValid() || Zombie->IsDead(); });
		WaveTimer += DeltaSeconds;
		AZSCZombieSpawner* Spawner = Marker->GetWaveSpawner();
		if (Spawner && Alive.Num() > 0 && WaveTimer >= WaveSpawnInterval && WaveZombies.Num() < Objective.Count)
		{
			WaveTimer = 0.f;
			const float Roll = FMath::FRand();
			const EZSCZombieType Type = Roll < 0.6f ? EZSCZombieType::Walker : (Roll < 0.85f ? EZSCZombieType::Runner : EZSCZombieType::Tank);
			if (AZSCZombie* Zombie = Spawner->SpawnZombie(Type))
			{
				WaveZombies.Add(Zombie);
				if (AZSCZombieAIController* AI = Cast<AZSCZombieAIController>(Zombie->GetController()))
				{
					AI->AlertToTarget(Alive[FMath::RandRange(0, Alive.Num() - 1)]);
				}
			}
		}
		if (ObjectiveTimer >= Objective.Duration)
		{
			NotifyAll(TEXT("¡Habéis resistido!"));
			CompleteObjective();
		}
		break;
	}
	}
}

void AZSCMissionDirector::HandleMarkerInteraction(AZSCMissionMarker* Marker, APawn* InstigatorPawn)
{
	AZSCCharacter* Player = Cast<AZSCCharacter>(InstigatorPawn);
	const FZSCObjective* Objective = GetObjective();
	if (!Player || !Marker)
	{
		return;
	}
	UZSCInventoryComponent* Inventory = Player->GetInventoryComponent();

	if (Objective && Objective->Type == EZSCObjectiveType::Interact && Marker->GetGroup() == Objective->Target && !Marker->IsUsed())
	{
		Marker->SetUsed(true);
		++Progress;
		UE_LOG(LogZSC, Log, TEXT("%s usa %s (%d/%d)."), *GetNameSafe(Player), *Marker->GetMarkerId().ToString(), Progress, Objective->Count);
		if (!Marker->GetStoryText().IsEmpty())
		{
			ShowBanner(FString::Printf(TEXT("Pista %d/%d"), Progress, Objective->Count), Marker->GetStoryText(), 9.f);
		}
		else
		{
			NotifyAll(FString::Printf(TEXT("Encontrado (%d/%d)"), Progress, Objective->Count));
		}
		return;
	}
	if (Objective && Objective->Type == EZSCObjectiveType::Deliver && Marker->GetMarkerId() == Objective->Target)
	{
		const FZSCItemInfo& Info = ZSC::GetItemInfo(Objective->Item);
		const int32 Removed = Inventory->RemoveItem(Objective->Item, Objective->Count - Progress);
		if (Removed <= 0)
		{
			Inventory->Notify(FString::Printf(TEXT("No llevas %s"), Info.Name));
			return;
		}
		Progress += Removed;
		NotifyAll(FString::Printf(TEXT("Entregado: %d %s (%d/%d)"), Removed, Info.Name, Progress, Objective->Count));
		UE_LOG(LogZSC, Log, TEXT("%s entrega %d %s (%d/%d)."), *GetNameSafe(Player), Removed, Info.Name, Progress, Objective->Count);
		return;
	}
	Inventory->Notify(TEXT("Ahora no hace falta"));
}

void AZSCMissionDirector::HandleSurvivorRescued(AZSCSurvivor* Survivor)
{
	if (const FZSCObjective* Objective = GetObjective())
	{
		if (Objective->Type == EZSCObjectiveType::Escort && Survivor && Survivor->GetSurvivorId() == Objective->Survivor)
		{
			NotifyAll(FString::Printf(TEXT("%s os sigue. Llevadla al refugio."), *Survivor->GetDisplayName()));
		}
	}
}

void AZSCMissionDirector::HandleAnyZombieDied(AZSCZombie* Zombie)
{
	const FZSCObjective* Objective = GetObjective();
	if (Objective && Objective->Type == EZSCObjectiveType::Kill)
	{
		++Progress;
	}
}

void AZSCMissionDirector::UpdateHighlights()
{
	const FZSCObjective* Objective = GetObjective();
	const AZSCSurvivor* Survivor = Objective && Objective->Type == EZSCObjectiveType::Escort ? FindSurvivor(Objective->Survivor) : nullptr;
	for (AZSCMissionMarker* Marker : Markers)
	{
		bool bOn = false;
		if (Objective)
		{
			switch (Objective->Type)
			{
			case EZSCObjectiveType::Interact: bOn = Marker->GetGroup() == Objective->Target && !Marker->IsUsed(); break;
			case EZSCObjectiveType::Escort:   bOn = Marker->GetMarkerId() == Objective->Target && Survivor && Survivor->IsFollowing(); break;
			case EZSCObjectiveType::Kill:     bOn = false; break;
			default:                          bOn = Marker->GetMarkerId() == Objective->Target; break;
			}
		}
		Marker->SetHighlighted(bOn);
	}
}

// ---------- Jugadores: reaparición cooperativa ----------

void AZSCMissionDirector::UpdatePlayers()
{
	const float Now = GetWorld()->GetTimeSeconds();
	const int32 NumPlayers = UGameplayStatics::GetNumPlayerControllers(this);
	int32 AliveCount = 0;
	for (int32 Index = 0; Index < NumPlayers; ++Index)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, Index);
		const AZSCCharacter* Player = PC ? Cast<AZSCCharacter>(PC->GetPawn()) : nullptr;
		if (!PC)
		{
			continue;
		}
		if (Player && !Player->IsDead())
		{
			++AliveCount;
			DeadSince.Remove(PC);
		}
		else if (!DeadSince.Contains(PC))
		{
			DeadSince.Add(PC, Now);
			if (NumPlayers > 1)
			{
				NotifyAll(FString::Printf(TEXT("¡Jugador %d ha caído!"), Index + 1));
			}
		}
	}
	if (NumPlayers == 0)
	{
		return;
	}
	// Si caen todos durante una misión, se reinicia (StartMission los hace reaparecer).
	if (AliveCount == 0 && GetObjective())
	{
		FailMission();
		return;
	}
	if (PendingStartTime > 0.f && AliveCount == 0)
	{
		return; // la misión empezará pronto y los traerá de vuelta
	}
	for (int32 Index = 0; Index < NumPlayers; ++Index)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, Index);
		const float* Since = PC ? DeadSince.Find(PC) : nullptr;
		if (Since && Now - *Since >= RespawnDelay)
		{
			RespawnPlayer(PC);
		}
	}
}

void AZSCMissionDirector::RespawnPlayer(APlayerController* PC)
{
	AGameModeBase* GameMode = GetWorld()->GetAuthGameMode();
	if (!PC || !GameMode)
	{
		return;
	}
	if (APawn* Old = PC->GetPawn())
	{
		PC->UnPossess();
		Old->Destroy();
	}
	GameMode->RestartPlayer(PC);
	DeadSince.Remove(PC);

	const int32 PlayerIndex = UGameplayStatics::GetPlayerControllerID(PC);
	const AZSCMissionMarker* Checkpoint = Missions.IsValidIndex(MissionIndex) ? FindMarker(Missions[MissionIndex].Checkpoint) : nullptr;
	if (APawn* Pawn = PC->GetPawn())
	{
		if (Checkpoint)
		{
			const FVector Location = Checkpoint->GetActorLocation() + FVector(0.f, (PlayerIndex - 0.5f) * 160.f, 110.f);
			Pawn->TeleportTo(Location, Checkpoint->GetActorRotation());
			PC->SetControlRotation(Checkpoint->GetActorRotation());
		}
		if (const AZSCCharacter* Player = Cast<AZSCCharacter>(Pawn))
		{
			Player->GetInventoryComponent()->Notify(TEXT("Has vuelto al punto de control"));
		}
	}
	UE_LOG(LogZSC, Log, TEXT("Jugador %d reaparece en %s."), PlayerIndex + 1, Checkpoint ? *Checkpoint->GetMarkerId().ToString() : TEXT("el inicio"));
}

float AZSCMissionDirector::GetRespawnRemaining(const APlayerController* PC) const
{
	for (const TPair<TWeakObjectPtr<APlayerController>, float>& Entry : DeadSince)
	{
		if (Entry.Key.Get() == PC)
		{
			return FMath::Max(0.f, RespawnDelay - (GetWorld()->GetTimeSeconds() - Entry.Value));
		}
	}
	return -1.f;
}

// ---------- Consultas ----------

const FZSCObjective* AZSCMissionDirector::GetObjective() const
{
	return Missions.IsValidIndex(MissionIndex) && Missions[MissionIndex].Objectives.IsValidIndex(ObjectiveIndex)
		? &Missions[MissionIndex].Objectives[ObjectiveIndex] : nullptr;
}

bool AZSCMissionDirector::HasActiveMission() const
{
	return GetObjective() != nullptr;
}

FString AZSCMissionDirector::GetMissionTitle() const
{
	return Missions.IsValidIndex(MissionIndex) ? FString::Printf(TEXT("Misión %d/%d: %s"), MissionIndex + 1, Missions.Num(), *Missions[MissionIndex].Title) : FString();
}

FString AZSCMissionDirector::GetObjectiveText() const
{
	const FZSCObjective* Objective = GetObjective();
	if (!Objective)
	{
		return FString();
	}
	switch (Objective->Type)
	{
	case EZSCObjectiveType::Reach:
	{
		const int32 Alive = GetAlivePlayers().Num();
		return Objective->bAllPlayers && Alive > 1 ? FString::Printf(TEXT("%s (%d/%d jugadores)"), *Objective->Description, Progress, Alive) : Objective->Description;
	}
	case EZSCObjectiveType::Interact:
	case EZSCObjectiveType::Kill:
		return FString::Printf(TEXT("%s (%d/%d)"), *Objective->Description, Progress, Objective->Count);
	case EZSCObjectiveType::Deliver:
		return FString::Printf(TEXT("%s (%d/%d) - el equipo lleva %d"), *Objective->Description, Progress, Objective->Count, GetTeamItemCount(Objective->Item));
	case EZSCObjectiveType::Escort:
	{
		const AZSCSurvivor* Survivor = FindSurvivor(Objective->Survivor);
		if (Survivor && !Survivor->IsFollowing())
		{
			return FString::Printf(TEXT("Encuentra a %s y háblale (Interactuar)"), *Survivor->GetDisplayName());
		}
		return Objective->Description;
	}
	case EZSCObjectiveType::Defend:
	{
		const int32 Remaining = FMath::CeilToInt(FMath::Max(0.f, Objective->Duration - ObjectiveTimer));
		const AZSCMissionMarker* Marker = FindMarker(Objective->Target);
		bool bAnyInside = false;
		for (const AZSCCharacter* Player : GetAlivePlayers())
		{
			bAnyInside |= Marker && Marker->IsInside(Player->GetActorLocation());
		}
		return FString::Printf(TEXT("%s (%d:%02d)%s"), *Objective->Description, Remaining / 60, Remaining % 60,
			bAnyInside ? TEXT("") : TEXT(" - ¡volved a la zona!"));
	}
	}
	return Objective->Description;
}

bool AZSCMissionDirector::GetObjectiveLocation(const FVector& From, FVector& OutLocation) const
{
	const FZSCObjective* Objective = GetObjective();
	if (!Objective)
	{
		return false;
	}
	if (Objective->Type == EZSCObjectiveType::Kill)
	{
		return false;
	}
	if (Objective->Type == EZSCObjectiveType::Interact)
	{
		float Best = TNumericLimits<float>::Max();
		for (const AZSCMissionMarker* Marker : Markers)
		{
			if (Marker->GetGroup() == Objective->Target && !Marker->IsUsed())
			{
				const float Dist = FVector::DistSquared(From, Marker->GetActorLocation());
				if (Dist < Best)
				{
					Best = Dist;
					OutLocation = Marker->GetActorLocation();
				}
			}
		}
		return Best < TNumericLimits<float>::Max();
	}
	if (Objective->Type == EZSCObjectiveType::Escort)
	{
		const AZSCSurvivor* Survivor = FindSurvivor(Objective->Survivor);
		if (Survivor && !Survivor->IsFollowing())
		{
			OutLocation = Survivor->GetActorLocation();
			return true;
		}
	}
	if (const AZSCMissionMarker* Marker = FindMarker(Objective->Target))
	{
		OutLocation = Marker->GetActorLocation();
		return true;
	}
	return false;
}

float AZSCMissionDirector::GetBannerAge() const
{
	return GetWorld()->GetTimeSeconds() - BannerTime;
}

AZSCMissionMarker* AZSCMissionDirector::FindMarker(FName Id) const
{
	if (Id.IsNone())
	{
		return nullptr;
	}
	for (AZSCMissionMarker* Marker : Markers)
	{
		if (Marker && Marker->GetMarkerId() == Id)
		{
			return Marker;
		}
	}
	return nullptr;
}

AZSCSurvivor* AZSCMissionDirector::FindSurvivor(FName Id) const
{
	for (AZSCSurvivor* Survivor : Survivors)
	{
		if (Survivor && Survivor->GetSurvivorId() == Id)
		{
			return Survivor;
		}
	}
	return nullptr;
}

TArray<AZSCCharacter*> AZSCMissionDirector::GetAlivePlayers() const
{
	TArray<AZSCCharacter*> Result;
	for (int32 Index = 0; Index < UGameplayStatics::GetNumPlayerControllers(this); ++Index)
	{
		AZSCCharacter* Player = Cast<AZSCCharacter>(UGameplayStatics::GetPlayerPawn(this, Index));
		if (Player && !Player->IsDead())
		{
			Result.Add(Player);
		}
	}
	return Result;
}

int32 AZSCMissionDirector::GetTeamItemCount(EZSCItemType Type) const
{
	int32 Total = 0;
	for (const AZSCCharacter* Player : GetAlivePlayers())
	{
		Total += Player->GetInventoryComponent()->CountItem(Type);
	}
	return Total;
}

void AZSCMissionDirector::ShowBanner(const FString& Title, const FString& Subtitle, float Duration)
{
	Banner = Title;
	BannerSubtitle = Subtitle;
	BannerDuration = Duration;
	BannerTime = GetWorld()->GetTimeSeconds();
}

void AZSCMissionDirector::NotifyAll(const FString& Message)
{
	for (AZSCCharacter* Player : GetAlivePlayers())
	{
		Player->GetInventoryComponent()->Notify(Message);
	}
}

// ---------- Pruebas ----------

void AZSCMissionDirector::DebugStartMission(int32 Index)
{
	if (Missions.IsValidIndex(Index))
	{
		bCampaignComplete = false;
		PendingStartTime = -1.f;
		StartMission(Index);
	}
}

void AZSCMissionDirector::DebugCompleteObjective()
{
	if (GetObjective())
	{
		CompleteObjective();
	}
}
