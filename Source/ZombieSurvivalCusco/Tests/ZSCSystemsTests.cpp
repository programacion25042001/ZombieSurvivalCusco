// Zombie Survival Cusco - pruebas automatizadas de los sistemas de juego (Fase 11).
//
// Se ejecutan sin abrir el mapa, en un mundo vacío temporal:
//   UnrealEditor-Cmd.exe ZombieSurvivalCusco.uproject -ExecCmds="Automation RunTests ZSC; Quit"
//     -unattended -nullrhi -nosplash -log
// o desde el editor: Herramientas > Session Frontend > Automation, filtro "ZSC".
//
// Cubren datos (objetos, armas, zombis, perfiles, campaña), inventario, supervivencia y el
// cálculo de la resolución interna en pantalla dividida.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "ZSCItemTypes.h"
#include "ZSCInventoryComponent.h"
#include "ZSCSurvivalComponent.h"
#include "ZSCWeaponTypes.h"
#include "ZSCZombieTypes.h"
#include "ZSCCharacterProfiles.h"
#include "ZSCMissionDirector.h"
#include "ZSCGameInstance.h"

namespace ZSCTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** Mundo de juego vacío con un actor que lleva inventario y supervivencia. */
	struct FTestWorld
	{
		UWorld* World = nullptr;

		FTestWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("ZSCPruebas"));
			FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
			Context.SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
		}

		~FTestWorld()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		/** Actor con supervivencia e inventario ya inicializados (BeginPlay hecho). */
		AActor* SpawnPlayerLike(UZSCInventoryComponent*& OutInventory, UZSCSurvivalComponent*& OutSurvival)
		{
			AActor* Actor = World->SpawnActor<AActor>();
			OutSurvival = NewObject<UZSCSurvivalComponent>(Actor);
			OutSurvival->RegisterComponent();
			OutInventory = NewObject<UZSCInventoryComponent>(Actor);
			OutInventory->RegisterComponent();
			Actor->DispatchBeginPlay();
			return Actor;
		}

		void Advance(float Seconds, float Step = 0.25f)
		{
			for (float Time = 0.f; Time < Seconds; Time += Step)
			{
				// Cada componente solo hace tick una vez por número de fotograma: se avanza
				// como lo haría el bucle principal del motor.
				++GFrameCounter;
				World->Tick(LEVELTICK_All, Step);
			}
		}
	};
}

// ---------------------------------------------------------------------------------------
// Datos fijos

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZSCItemDataTest, "ZSC.Datos.Objetos", ZSCTests::Flags)
bool FZSCItemDataTest::RunTest(const FString& Parameters)
{
	for (int32 Index = 0; Index < ZSC::NumItemTypes; ++Index)
	{
		const FZSCItemInfo& Info = ZSC::GetItemInfo(static_cast<EZSCItemType>(Index));
		const FString Name = Info.Name;
		TestFalse(FString::Printf(TEXT("Objeto %d tiene nombre"), Index), Name.IsEmpty());
		TestTrue(FString::Printf(TEXT("%s: pila >= 1"), *Name), Info.MaxStack >= 1);
		if (Info.bResource)
		{
			TestTrue(FString::Printf(TEXT("%s: recurso sin efectos"), *Name),
				Info.Health == 0.f && Info.Hunger == 0.f && Info.Thirst == 0.f && Info.Stamina == 0.f);
		}
		else
		{
			TestTrue(FString::Printf(TEXT("%s: consumible con algún efecto"), *Name),
				Info.Health > 0.f || Info.Hunger > 0.f || Info.Thirst > 0.f || Info.Stamina > 0.f);
			TestTrue(FString::Printf(TEXT("%s: tarda en usarse"), *Name), Info.UseTime > 0.f);
		}
	}
	// Un tipo fuera de rango no debe romper nada (se ajusta al último).
	TestEqual(TEXT("Índice fuera de rango ajustado"), FString(ZSC::GetItemInfo(static_cast<EZSCItemType>(200)).Name),
		FString(ZSC::GetItemInfo(static_cast<EZSCItemType>(ZSC::NumItemTypes - 1)).Name));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZSCWeaponDataTest, "ZSC.Datos.Armas", ZSCTests::Flags)
bool FZSCWeaponDataTest::RunTest(const FString& Parameters)
{
	for (int32 Index = 0; Index < ZSC::NumWeaponTypes; ++Index)
	{
		const EZSCWeaponType Type = static_cast<EZSCWeaponType>(Index);
		const FZSCWeaponStats S = FZSCWeaponStats::ForType(Type);
		const FString Name = ZSCWeaponTypeName(Type);
		TestTrue(Name + TEXT(": daño y perdigones"), S.Damage > 0.f && S.Pellets >= 1);
		TestTrue(Name + TEXT(": cadencia"), S.FireInterval > 0.f);
		TestTrue(Name + TEXT(": cargador"), S.MagazineSize > 0);
		TestTrue(Name + TEXT(": reserva inicial <= máxima"), S.StartReserve >= 0 && S.StartReserve <= S.MaxReserve);
		TestTrue(Name + TEXT(": caja de munición"), S.AmmoBoxAmount > 0 && S.AmmoBoxAmount <= S.MaxReserve);
		TestTrue(Name + TEXT(": apuntar reduce la dispersión"), S.SpreadAim <= S.SpreadHip);
		TestTrue(Name + TEXT(": retroceso mínimo <= máximo"), S.RecoilPitchMin <= S.RecoilPitchMax);
		TestTrue(Name + TEXT(": alcance"), S.Range > 0.f);
		TestTrue(Name + TEXT(": la cabeza hace más daño"), S.HeadshotMultiplier >= 1.f);
	}
	TestTrue(TEXT("Solo el rifle es automático"),
		FZSCWeaponStats::ForType(EZSCWeaponType::Rifle).bAutomatic
		&& !FZSCWeaponStats::ForType(EZSCWeaponType::Pistol).bAutomatic
		&& !FZSCWeaponStats::ForType(EZSCWeaponType::Shotgun).bAutomatic);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZSCZombieDataTest, "ZSC.Datos.Zombis", ZSCTests::Flags)
bool FZSCZombieDataTest::RunTest(const FString& Parameters)
{
	const EZSCZombieType Types[] = { EZSCZombieType::Walker, EZSCZombieType::Runner, EZSCZombieType::Tank, EZSCZombieType::Screamer };
	for (EZSCZombieType Type : Types)
	{
		const FZSCZombieStats S = FZSCZombieStats::ForType(Type);
		const FString Name = StaticEnum<EZSCZombieType>()->GetNameStringByValue(static_cast<int64>(Type));
		TestTrue(Name + TEXT(": salud"), S.MaxHealth > 0.f);
		TestTrue(Name + TEXT(": persigue más rápido de lo que patrulla"), S.ChaseSpeed > S.PatrolSpeed);
		TestTrue(Name + TEXT(": ataque"), S.AttackDamage > 0.f && S.AttackRange > 0.f && S.AttackCooldown > 0.f);
		TestTrue(Name + TEXT(": visión"), S.SightRadius > 0.f && S.LoseSightTime > 0.f);
		TestTrue(Name + TEXT(": escala razonable"), S.Scale > 0.5f && S.Scale < 2.f);
	}
	const FZSCZombieStats Walker = FZSCZombieStats::ForType(EZSCZombieType::Walker);
	const FZSCZombieStats Runner = FZSCZombieStats::ForType(EZSCZombieType::Runner);
	const FZSCZombieStats Tank = FZSCZombieStats::ForType(EZSCZombieType::Tank);
	TestTrue(TEXT("Corredor más rápido que caminante"), Runner.ChaseSpeed > Walker.ChaseSpeed);
	TestTrue(TEXT("Corredor con menos salud que caminante"), Runner.MaxHealth < Walker.MaxHealth);
	TestTrue(TEXT("Tanque con más salud y daño"), Tank.MaxHealth > Walker.MaxHealth && Tank.AttackDamage > Walker.AttackDamage);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZSCProfilesTest, "ZSC.Datos.Personajes", ZSCTests::Flags)
bool FZSCProfilesTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Al menos 4 personajes (uno por jugador)"), ZSCProfiles::Num() >= 4);
	TSet<FString> Names;
	for (int32 Index = 0; Index < ZSCProfiles::Num(); ++Index)
	{
		const FZSCCharacterProfile& Profile = ZSCProfiles::Get(Index);
		const FString Name = Profile.Name;
		TestFalse(FString::Printf(TEXT("Personaje %d con nombre"), Index), Name.IsEmpty());
		TestFalse(Name + TEXT(": rol"), FString(Profile.Role).IsEmpty());
		TestFalse(Name + TEXT(": nombre repetido"), Names.Contains(Name));
		Names.Add(Name);
	}
	TestEqual(TEXT("Índice negativo ajustado"), FString(ZSCProfiles::Get(-5).Name), FString(ZSCProfiles::Get(0).Name));
	TestEqual(TEXT("Índice grande ajustado"), FString(ZSCProfiles::Get(999).Name), FString(ZSCProfiles::Get(ZSCProfiles::Num() - 1).Name));
	for (int32 Player = 1; Player <= 4; ++Player)
	{
		for (int32 Other = Player + 1; Other <= 4; ++Other)
		{
			TestFalse(FString::Printf(TEXT("Colores de J%d y J%d distintos"), Player, Other),
				ZSCProfiles::PlayerColor(Player).Equals(ZSCProfiles::PlayerColor(Other), 0.01f));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZSCCampaignTest, "ZSC.Datos.Campana", ZSCTests::Flags)
bool FZSCCampaignTest::RunTest(const FString& Parameters)
{
	const TArray<FZSCMission> Campaign = AZSCMissionDirector::MakeCuscoCampaign();
	TestTrue(TEXT("La campaña tiene misiones"), Campaign.Num() > 0);
	for (int32 MissionIndex = 0; MissionIndex < Campaign.Num(); ++MissionIndex)
	{
		const FZSCMission& Mission = Campaign[MissionIndex];
		const FString Label = FString::Printf(TEXT("Misión %d (%s)"), MissionIndex + 1, *Mission.Title);
		TestFalse(Label + TEXT(": título"), Mission.Title.IsEmpty());
		TestFalse(Label + TEXT(": presentación"), Mission.Briefing.IsEmpty());
		TestTrue(Label + TEXT(": objetivos"), Mission.Objectives.Num() > 0);
		TestFalse(Label + TEXT(": punto de reaparición"), Mission.Checkpoint.IsNone());
		TestTrue(Label + TEXT(": recompensa"), Mission.RewardCount >= 0);
		for (int32 ObjectiveIndex = 0; ObjectiveIndex < Mission.Objectives.Num(); ++ObjectiveIndex)
		{
			const FZSCObjective& Objective = Mission.Objectives[ObjectiveIndex];
			const FString ObjLabel = FString::Printf(TEXT("%s, objetivo %d"), *Label, ObjectiveIndex + 1);
			TestFalse(ObjLabel + TEXT(": texto"), Objective.Description.IsEmpty());
			TestTrue(ObjLabel + TEXT(": cantidad"), Objective.Count >= 1);
			if (Objective.Type != EZSCObjectiveType::Kill)
			{
				TestFalse(ObjLabel + TEXT(": marcador"), Objective.Target.IsNone());
			}
			if (Objective.Type == EZSCObjectiveType::Escort)
			{
				TestFalse(ObjLabel + TEXT(": sobreviviente"), Objective.Survivor.IsNone());
			}
			if (Objective.Type == EZSCObjectiveType::Defend)
			{
				TestTrue(ObjLabel + TEXT(": duración"), Objective.Duration > 0.f);
			}
			if (Objective.Type == EZSCObjectiveType::Deliver)
			{
				TestTrue(ObjLabel + TEXT(": se entrega un recurso o consumible válido"),
					static_cast<int32>(Objective.Item) < ZSC::NumItemTypes);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZSCSplitScreenPercentTest, "ZSC.Rendimiento.ResolucionPantallaDividida", ZSCTests::Flags)
bool FZSCSplitScreenPercentTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("1 jugador: 100 %"), UZSCGameInstance::ComputeSplitScreenPercent(1, FVector2D(1920, 1080)), 100.f);
	TestEqual(TEXT("2 jugadores a 720p: 80 %"), UZSCGameInstance::ComputeSplitScreenPercent(2, FVector2D(1280, 720)), 80.f);
	TestEqual(TEXT("3 jugadores a 720p: 70 %"), UZSCGameInstance::ComputeSplitScreenPercent(3, FVector2D(1280, 720)), 70.f);
	TestEqual(TEXT("2 jugadores a 1080p: 65 %"), UZSCGameInstance::ComputeSplitScreenPercent(2, FVector2D(1920, 1080)), 65.f);
	TestEqual(TEXT("4 jugadores a 1080p: 60 %"), UZSCGameInstance::ComputeSplitScreenPercent(4, FVector2D(1920, 1080)), 60.f);
	TestEqual(TEXT("2 jugadores, ventana pequeña: 80 %"), UZSCGameInstance::ComputeSplitScreenPercent(2, FVector2D(800, 600)), 80.f);
	const float Mid = UZSCGameInstance::ComputeSplitScreenPercent(2, FVector2D(1366, 768));
	TestTrue(TEXT("2 jugadores a 1366x768: entre 65 y 80 %"), Mid > 65.f && Mid < 80.f);
	TestEqual(TEXT("Ventana sin tamaño (aún no creada): valor base"), UZSCGameInstance::ComputeSplitScreenPercent(2, FVector2D::ZeroVector), 80.f);
	// Nunca por encima del nivel de calidad (Media = 71 %).
	TestEqual(TEXT("Calidad media a 720p: se queda en 71 %"), UZSCGameInstance::ComputeSplitScreenPercent(2, FVector2D(1280, 720), 71.f), 71.f);
	TestEqual(TEXT("Calidad media a 1080p: baja a 65 %"), UZSCGameInstance::ComputeSplitScreenPercent(2, FVector2D(1920, 1080), 71.f), 65.f);
	TestEqual(TEXT("Calidad media, 1 jugador: sin cambios"), UZSCGameInstance::ComputeSplitScreenPercent(1, FVector2D(1920, 1080), 71.f), 71.f);
	return true;
}

// ---------------------------------------------------------------------------------------
// Inventario y supervivencia (en un mundo vacío)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZSCInventoryStackTest, "ZSC.Inventario.Apilar", ZSCTests::Flags)
bool FZSCInventoryStackTest::RunTest(const FString& Parameters)
{
	ZSCTests::FTestWorld TestWorld;
	UZSCInventoryComponent* Inventory = nullptr;
	UZSCSurvivalComponent* Survival = nullptr;
	TestWorld.SpawnPlayerLike(Inventory, Survival);

	// Objetos iniciales: 1 venda y 1 agua.
	TestEqual(TEXT("Empieza con 1 venda"), Inventory->CountItem(EZSCItemType::Bandage), 1);
	TestEqual(TEXT("Empieza con 1 agua"), Inventory->CountItem(EZSCItemType::Water), 1);
	TestEqual(TEXT("6 casillas"), Inventory->GetSlots().Num(), 6);

	// Completa primero la pila existente (venda, pila de 5) y luego usa casillas libres.
	TestEqual(TEXT("Añade 6 vendas"), Inventory->AddItem(EZSCItemType::Bandage, 6), 6);
	TestEqual(TEXT("7 vendas en total"), Inventory->CountItem(EZSCItemType::Bandage), 7);
	int32 BandageSlots = 0;
	for (const FZSCInventorySlot& Slot : Inventory->GetSlots())
	{
		BandageSlots += (!Slot.IsEmpty() && Slot.Type == EZSCItemType::Bandage) ? 1 : 0;
	}
	TestEqual(TEXT("Las vendas ocupan 2 casillas (5 + 2)"), BandageSlots, 2);

	// Espacio libre: 3 casillas vacías * 20 de chatarra.
	TestEqual(TEXT("Hueco para chatarra"), Inventory->GetFreeSpaceFor(EZSCItemType::Scrap), 60);
	TestEqual(TEXT("Solo caben 60 de chatarra"), Inventory->AddItem(EZSCItemType::Scrap, 100), 60);
	TestEqual(TEXT("Lleno: no cabe un botiquín"), Inventory->AddItem(EZSCItemType::Medkit, 1), 0);
	TestEqual(TEXT("Pero sí caben 3 vendas más en su pila"), Inventory->AddItem(EZSCItemType::Bandage, 10), 3);

	// Quitar.
	TestEqual(TEXT("Quita 70 de chatarra (solo hay 60)"), Inventory->RemoveItem(EZSCItemType::Scrap, 70), 60);
	TestEqual(TEXT("Sin chatarra"), Inventory->CountItem(EZSCItemType::Scrap), 0);
	TestEqual(TEXT("Cantidades negativas no hacen nada"), Inventory->AddItem(EZSCItemType::Food, -3), 0);
	TestEqual(TEXT("Quitar lo que no hay"), Inventory->RemoveItem(EZSCItemType::Fuel, 1), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZSCInventoryUseTest, "ZSC.Inventario.Usar", ZSCTests::Flags)
bool FZSCInventoryUseTest::RunTest(const FString& Parameters)
{
	ZSCTests::FTestWorld TestWorld;
	UZSCInventoryComponent* Inventory = nullptr;
	UZSCSurvivalComponent* Survival = nullptr;
	TestWorld.SpawnPlayerLike(Inventory, Survival);

	// Con la salud llena no se gasta el botiquín.
	Inventory->AddItem(EZSCItemType::Medkit, 1);
	TestFalse(TEXT("Botiquín con salud completa: no se usa"), Inventory->UseItem(EZSCItemType::Medkit));
	TestEqual(TEXT("El botiquín sigue ahí"), Inventory->CountItem(EZSCItemType::Medkit), 1);

	// Los recursos no se usan.
	Inventory->AddItem(EZSCItemType::Scrap, 1);
	TestFalse(TEXT("La chatarra no se usa"), Inventory->UseItem(EZSCItemType::Scrap));

	// Herido: el botiquín tarda 2 s y cura 60.
	Survival->SetValues(30.f, -1.f, -1.f, -1.f);
	TestTrue(TEXT("Empieza a usar el botiquín"), Inventory->UseItem(EZSCItemType::Medkit));
	TestTrue(TEXT("Está usándolo"), Inventory->IsUsingItem());
	TestFalse(TEXT("No se puede usar otro a la vez"), Inventory->UseItem(EZSCItemType::Bandage));
	TestWorld.Advance(1.0f);
	TestTrue(TEXT("A 1 s todavía no termina"), Inventory->IsUsingItem());
	TestEqual(TEXT("A 1 s no ha curado"), Survival->GetHealth(), 30.f);
	TestWorld.Advance(1.5f);
	TestFalse(TEXT("A 2,5 s ya terminó"), Inventory->IsUsingItem());
	TestEqual(TEXT("Salud 30 + 60"), Survival->GetHealth(), 90.f);
	TestEqual(TEXT("Botiquín gastado"), Inventory->CountItem(EZSCItemType::Medkit), 0);

	// Cancelar no gasta el objeto.
	Survival->SetValues(-1.f, -1.f, -1.f, 40.f);
	TestTrue(TEXT("Empieza a beber"), Inventory->UseItem(EZSCItemType::Water));
	Inventory->CancelUse();
	TestWorld.Advance(1.5f);
	TestEqual(TEXT("Agua no gastada al cancelar"), Inventory->CountItem(EZSCItemType::Water), 1);
	TestTrue(TEXT("Sed sin cambiar al cancelar (solo baja con el tiempo)"), Survival->GetThirst() <= 40.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZSCInventoryGiveTest, "ZSC.Inventario.Dar", ZSCTests::Flags)
bool FZSCInventoryGiveTest::RunTest(const FString& Parameters)
{
	ZSCTests::FTestWorld TestWorld;
	UZSCInventoryComponent* A = nullptr;
	UZSCInventoryComponent* B = nullptr;
	UZSCSurvivalComponent* SurvivalA = nullptr;
	UZSCSurvivalComponent* SurvivalB = nullptr;
	TestWorld.SpawnPlayerLike(A, SurvivalA);
	TestWorld.SpawnPlayerLike(B, SurvivalB);

	const int32 Before = A->CountItem(EZSCItemType::Bandage) + B->CountItem(EZSCItemType::Bandage);
	TestTrue(TEXT("Selección inicial en la venda"), A->GetSlots()[A->GetSelectedIndex()].Type == EZSCItemType::Bandage);
	TestTrue(TEXT("Da una venda"), A->GiveSelectedTo(B));
	TestEqual(TEXT("A sin vendas"), A->CountItem(EZSCItemType::Bandage), 0);
	TestEqual(TEXT("B con 2 vendas"), B->CountItem(EZSCItemType::Bandage), 2);
	TestEqual(TEXT("El total no cambia"), A->CountItem(EZSCItemType::Bandage) + B->CountItem(EZSCItemType::Bandage), Before);
	TestFalse(TEXT("No se da a sí mismo"), A->GiveSelectedTo(A));
	TestFalse(TEXT("No se da a nadie"), A->GiveSelectedTo(nullptr));

	// B lleno: no recibe y A no pierde nada.
	B->AddItem(EZSCItemType::Fuel, 100);
	A->AddItem(EZSCItemType::Medkit, 1);
	while (A->GetSlots()[A->GetSelectedIndex()].Type != EZSCItemType::Medkit)
	{
		A->CycleSelection(1);
	}
	TestFalse(TEXT("Inventario del compañero lleno"), A->GiveSelectedTo(B));
	TestEqual(TEXT("A conserva el botiquín"), A->CountItem(EZSCItemType::Medkit), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZSCSurvivalTest, "ZSC.Supervivencia.Valores", ZSCTests::Flags)
bool FZSCSurvivalTest::RunTest(const FString& Parameters)
{
	ZSCTests::FTestWorld TestWorld;
	UZSCInventoryComponent* Inventory = nullptr;
	UZSCSurvivalComponent* Survival = nullptr;
	TestWorld.SpawnPlayerLike(Inventory, Survival);

	TestEqual(TEXT("Salud inicial"), Survival->GetHealth(), Survival->GetMaxHealth());
	TestEqual(TEXT("Hambre inicial"), Survival->GetHunger(), 100.f);
	TestEqual(TEXT("Sed inicial"), Survival->GetThirst(), 100.f);

	TestEqual(TEXT("Daño aplicado"), Survival->ApplyDamage(40.f), 40.f);
	TestEqual(TEXT("Curación limitada al máximo"), Survival->Heal(100.f), 40.f);
	TestEqual(TEXT("Daño negativo ignorado"), Survival->ApplyDamage(-10.f), 0.f);

	// Resistencia: saltar gasta, agotarse impide correr.
	TestTrue(TEXT("Puede correr"), Survival->CanSprint());
	TestTrue(TEXT("Gasta resistencia"), Survival->TrySpendStamina(30.f));
	TestFalse(TEXT("No gasta más de la que tiene"), Survival->TrySpendStamina(500.f));
	Survival->SetValues(-1.f, 0.f, -1.f, -1.f);
	TestTrue(TEXT("Agotado"), Survival->IsExhausted());
	TestFalse(TEXT("Agotado no corre"), Survival->CanSprint());
	Survival->RestoreStamina(10.f);
	TestTrue(TEXT("Sigue agotado con poca resistencia"), Survival->IsExhausted());
	Survival->RestoreStamina(50.f);
	TestFalse(TEXT("Se recupera al pasar el mínimo"), Survival->IsExhausted());

	// Hambre y sed bajan con el tiempo; a 0 se pierde salud.
	Survival->SetNeedsTimeScale(50.f);
	TestWorld.Advance(4.f);
	TestTrue(TEXT("El hambre baja"), Survival->GetHunger() < 100.f);
	TestTrue(TEXT("La sed baja"), Survival->GetThirst() < 100.f);
	Survival->SetValues(100.f, -1.f, 0.f, 0.f);
	Survival->SetNeedsTimeScale(1.f);
	TestWorld.Advance(3.f);
	TestTrue(TEXT("Sin comida ni agua pierde salud"), Survival->GetHealth() < 100.f);

	// Al llegar a 0 avisa una sola vez y no se cura.
	Survival->ApplyDamage(1000.f);
	TestTrue(TEXT("Salud agotada"), Survival->IsDepleted());
	TestEqual(TEXT("No se cura muerto"), Survival->Heal(50.f), 0.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
