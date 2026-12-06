// Zombie Survival Cusco - medición de rendimiento (Fase 11).

#include "ZSCPerformanceSubsystem.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCGameMode.h"
#include "ZSCZombie.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RenderTimer.h"

// Escenas de la prueba automática. Los comandos (separados por '|') los ejecuta el Jugador 1.
// La primera escena es de calentamiento (compilación de sombreadores, carga) y no se guarda.
const UZSCPerformanceSubsystem::FSegment UZSCPerformanceSubsystem::Segments[] = {
	{ TEXT("Calentamiento"), 20.f, TEXT("ZSCDios 1 1|ZSCDios 1 2|ZSCDios 1 3|ZSCDios 1 4|ZSCHora 12|ZSCLluvia 0") },
	{ TEXT("Dia"), 30.f, TEXT("ZSCHora 12") },
	{ TEXT("Noche"), 30.f, TEXT("ZSCHora 22") },
	{ TEXT("Noche y lluvia"), 30.f, TEXT("ZSCLluvia 1") },
	{ TEXT("Combate (noche, lluvia, +12 zombis)"), 40.f,
		TEXT("ZSCZombi 0 700|ZSCZombi 0 900|ZSCZombi 1 1100|ZSCZombi 0 1300|ZSCZombi 2 1500|ZSCZombi 0 800|")
		TEXT("ZSCZombi 1 1000|ZSCZombi 0 1200|ZSCZombi 3 1600|ZSCZombi 0 1400|ZSCZombi 1 950|ZSCZombi 0 1050") },
};
const int32 UZSCPerformanceSubsystem::NumSegments = UE_ARRAY_COUNT(UZSCPerformanceSubsystem::Segments);

void FZSCPerfWindow::Add(float DeltaSeconds, double InGameMs, double InRenderMs, double InGpuMs)
{
	const float Ms = DeltaSeconds * 1000.f;
	++Frames;
	Seconds += DeltaSeconds;
	GameMs += InGameMs;
	RenderMs += InRenderMs;
	GpuMs += InGpuMs;
	WorstFrameMs = FMath::Max(WorstFrameMs, double(Ms));
	FramesOver50Ms += Ms > 50.f ? 1 : 0;
	FrameMs.Add(Ms);
}

double FZSCPerfWindow::LowFps() const
{
	if (FrameMs.Num() == 0)
	{
		return 0.0;
	}
	TArray<float> Sorted = FrameMs;
	Sorted.Sort(TGreater<float>());
	const int32 Count = FMath::Max(1, FMath::CeilToInt(Sorted.Num() * 0.01f));
	double Sum = 0.0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Sum += Sorted[Index];
	}
	return Sum > 0.0 ? 1000.0 * Count / Sum : 0.0;
}

UZSCPerformanceSubsystem* UZSCPerformanceSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UZSCPerformanceSubsystem>() : nullptr;
}

bool UZSCPerformanceSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UZSCPerformanceSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Solo en la partida (no en el menú principal).
	if (!Cast<AZSCGameMode>(InWorld.GetAuthGameMode()))
	{
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("ZSCRendimiento")))
	{
		SetPeriodicLog(true);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("ZSCBench")))
	{
		bBenchmark = true;
		UE_LOG(LogZSC, Log, TEXT("Prueba de rendimiento: %d escenas tras %.0f s de calentamiento."), NumSegments - 1, Segments[0].Seconds);
		StartSegment(0);
	}
}

void UZSCPerformanceSubsystem::Deinitialize()
{
	if (bBenchmark && Segment >= 0)
	{
		UE_LOG(LogZSC, Warning, TEXT("Prueba de rendimiento interrumpida en la escena %d."), Segment);
	}
	Super::Deinitialize();
}

TStatId UZSCPerformanceSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UZSCPerformanceSubsystem, STATGROUP_Tickables);
}

void UZSCPerformanceSubsystem::SetPeriodicLog(bool bEnable)
{
	bPeriodic = bEnable;
	Periodic.Reset();
	UE_LOG(LogZSC, Log, TEXT("Medición de rendimiento %s (resumen cada %.0f s)."), bEnable ? TEXT("activada") : TEXT("desactivada"), PeriodSeconds);
}

void UZSCPerformanceSubsystem::Tick(float DeltaTime)
{
	if (!bPeriodic && !bBenchmark)
	{
		return;
	}
	SampleFrame(DeltaTime);

	if (bPeriodic && Periodic.Seconds >= PeriodSeconds)
	{
		LogWindow(TEXT("cada 10 s"), Periodic);
		Periodic.Reset();
	}

	if (bBenchmark && Segment >= 0)
	{
		SweepCameras(DeltaTime);
		SegmentTime += DeltaTime;
		if (SegmentTime >= Segments[Segment].Seconds)
		{
			if (Segment > 0)
			{
				LogWindow(Segments[Segment].Name, SegmentWindow);
			}
			if (Segment + 1 < NumSegments)
			{
				StartSegment(Segment + 1);
			}
			else
			{
				FinishBenchmark();
			}
		}
	}
}

void UZSCPerformanceSubsystem::SampleFrame(float DeltaTime)
{
	// Tiempos del fotograma anterior que publica el motor (los mismos que "stat unit").
	const double GameMs = FPlatformTime::ToMilliseconds(GGameThreadTime);
	const double RenderMs = FPlatformTime::ToMilliseconds(GRenderThreadTime);
	const double GpuMs = FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0));
	if (bPeriodic)
	{
		Periodic.Add(DeltaTime, GameMs, RenderMs, GpuMs);
	}
	if (bBenchmark && Segment > 0)
	{
		SegmentWindow.Add(DeltaTime, GameMs, RenderMs, GpuMs);
	}
}

void UZSCPerformanceSubsystem::LogWindow(const TCHAR* Label, const FZSCPerfWindow& Window)
{
	if (Window.Frames == 0)
	{
		return;
	}
	int32 Zombies = 0;
	for (TActorIterator<AZSCZombie> It(GetWorld()); It; ++It)
	{
		++Zombies;
	}
	const double MemoryMb = double(FPlatformMemory::GetStats().UsedPhysical) / (1024.0 * 1024.0);
	const double Frames = Window.Frames;
	const FString Line = FString::Printf(
		TEXT("%.1f FPS (1%% bajo %.1f) | juego %.1f ms, render %.1f ms, GPU %.1f ms | peor %.0f ms, %d fotogramas > 50 ms | %d zombis | %.0f MB"),
		Window.AverageFps(), Window.LowFps(), Window.GameMs / Frames, Window.RenderMs / Frames, Window.GpuMs / Frames,
		Window.WorstFrameMs, Window.FramesOver50Ms, Zombies, MemoryMb);
	UE_LOG(LogZSC, Log, TEXT("Rendimiento [%s]: %s"), Label, *Line);

	if (bBenchmark)
	{
		SummaryLines.Add(FString::Printf(TEXT("%-38s %s"), Label, *Line));
		CsvRows.Add(FString::Printf(TEXT("\"%s\",%s,%.1f,%.1f,%.2f,%.2f,%.2f,%.0f,%d,%d,%.0f"),
			Label, *DescribeSetup().Replace(TEXT(", "), TEXT(",")), Window.AverageFps(), Window.LowFps(),
			Window.GameMs / Frames, Window.RenderMs / Frames, Window.GpuMs / Frames,
			Window.WorstFrameMs, Window.FramesOver50Ms, Zombies, MemoryMb));
	}
}

FString UZSCPerformanceSubsystem::DescribeSetup() const
{
	const int32 Players = UGameplayStatics::GetNumPlayerControllers(GetWorld());
	FIntPoint Size(0, 0);
	if (const UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		FVector2D ViewSize;
		Viewport->GetViewportSize(ViewSize);
		Size = FIntPoint(FMath::RoundToInt(ViewSize.X), FMath::RoundToInt(ViewSize.Y));
	}
	float ScreenPercentage = 100.f;
	if (const IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
	{
		ScreenPercentage = CVar->GetFloat();
	}
	int32 Quality = -1;
	if (const UGameUserSettings* User = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		Quality = User->GetOverallScalabilityLevel();
	}
	// Mismo orden que las columnas del CSV: jugadores, resolución, % de pantalla, calidad.
	return FString::Printf(TEXT("%d jugadores, %dx%d, %.0f %%, calidad %d"), Players, Size.X, Size.Y, ScreenPercentage, Quality);
}

void UZSCPerformanceSubsystem::StartSegment(int32 Index)
{
	Segment = Index;
	SegmentTime = 0.f;
	SegmentWindow.Reset();
	UE_LOG(LogZSC, Log, TEXT("Prueba de rendimiento: escena \"%s\" (%.0f s, %s)."), Segments[Index].Name, Segments[Index].Seconds, *DescribeSetup());
	RunCommands(Segments[Index].Commands);

	// -ZSCBenchCmd="cmd1,cmd2": comandos extra al empezar la primera escena medida (experimentos).
	FString Extra;
	if (Index == 1 && FParse::Value(FCommandLine::Get(), TEXT("ZSCBenchCmd="), Extra, false))
	{
		Extra.ReplaceInline(TEXT("\""), TEXT(""));
		Extra.ReplaceInline(TEXT(","), TEXT("|"));
		UE_LOG(LogZSC, Log, TEXT("Prueba de rendimiento: comandos extra \"%s\"."), *Extra);
		RunCommands(*Extra);
	}
}

void UZSCPerformanceSubsystem::RunCommands(const TCHAR* Commands)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC || !Commands)
	{
		return;
	}
	TArray<FString> List;
	FString(Commands).ParseIntoArray(List, TEXT("|"));
	for (const FString& Command : List)
	{
		PC->ConsoleCommand(Command);
	}
}

void UZSCPerformanceSubsystem::SweepCameras(float DeltaTime)
{
	// Cada jugador gira la cámara despacio para medir vistas variadas de la ciudad.
	const int32 Players = UGameplayStatics::GetNumPlayerControllers(GetWorld());
	for (int32 Index = 0; Index < Players; ++Index)
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), Index))
		{
			FRotator Rotation = PC->GetControlRotation();
			Rotation.Yaw += DeltaTime * (12.f + 6.f * Index) * (Index % 2 == 0 ? 1.f : -1.f);
			Rotation.Pitch = -8.f;
			PC->SetControlRotation(Rotation);
		}
	}
}

void UZSCPerformanceSubsystem::FinishBenchmark()
{
	bBenchmark = false;
	Segment = -1;

	const FString Header = TEXT("escena,jugadores,resolucion,porcentaje_pantalla,calidad,fps_medio,fps_1pc_bajo,juego_ms,render_ms,gpu_ms,peor_ms,fotogramas_mas_50ms,zombis,memoria_mb");
	const FString Csv = Header + LINE_TERMINATOR + FString::Join(CsvRows, LINE_TERMINATOR) + LINE_TERMINATOR;
	const FString File = FPaths::ProjectSavedDir() / TEXT("Benchmarks") /
		FString::Printf(TEXT("ZSC_Bench_%dJ_%s.csv"), UGameplayStatics::GetNumPlayerControllers(GetWorld()), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	const bool bSaved = FFileHelper::SaveStringToFile(Csv, *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);

	UE_LOG(LogZSC, Log, TEXT("===== Prueba de rendimiento terminada (%s) ====="), *DescribeSetup());
	for (const FString& Line : SummaryLines)
	{
		UE_LOG(LogZSC, Log, TEXT("  %s"), *Line);
	}
	UE_LOG(LogZSC, Log, TEXT("Resultados %s en %s"), bSaved ? TEXT("guardados") : TEXT("NO guardados"), *FPaths::ConvertRelativePathToFull(File));

	if (!FParse::Param(FCommandLine::Get(), TEXT("ZSCBenchNoQuit")))
	{
		FPlatformMisc::RequestExit(false, TEXT("ZSCBench"));
	}
}
