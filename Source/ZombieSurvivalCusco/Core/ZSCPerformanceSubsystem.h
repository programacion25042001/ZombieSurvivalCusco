// Zombie Survival Cusco - medición de rendimiento (Fase 11).
//
// Mide cada fotograma (FPS, tiempo del hilo de juego, de render y de la GPU) y lo
// resume en el registro (LogZSC) y en un CSV de Saved/Benchmarks.
//
//   -ZSCRendimiento        en la línea de comandos: resumen cada 10 s en el registro.
//   ZSCRendimiento 1/0     comando de consola (jugador): lo mismo durante la partida.
//   -ZSCBench              prueba automática: recorre escenas fijas (día, noche, lluvia,
//                          combate), las mide por separado, guarda el CSV y cierra el juego.
//
// Solo existe en mundos de juego (no en el editor ni en el menú principal).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ZSCPerformanceSubsystem.generated.h"

/** Valores acumulados de un tramo de medición. */
struct FZSCPerfWindow
{
	int32 Frames = 0;
	double Seconds = 0.0;
	double GameMs = 0.0;
	double RenderMs = 0.0;
	double GpuMs = 0.0;
	double WorstFrameMs = 0.0;
	int32 FramesOver50Ms = 0;
	TArray<float> FrameMs;

	void Reset() { *this = FZSCPerfWindow(); }
	void Add(float DeltaSeconds, double InGameMs, double InRenderMs, double InGpuMs);
	double AverageFps() const { return Seconds > 0.0 ? Frames / Seconds : 0.0; }
	/** FPS del 1 % de fotogramas más lentos (tirones). */
	double LowFps() const;
};

UCLASS()
class ZOMBIESURVIVALCUSCO_API UZSCPerformanceSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UZSCPerformanceSubsystem* Get(const UObject* WorldContext);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Activa o desactiva el resumen periódico en el registro. */
	void SetPeriodicLog(bool bEnable);
	bool IsBenchmarkRunning() const { return bBenchmark; }

private:
	struct FSegment
	{
		const TCHAR* Name;
		float Seconds;
		const TCHAR* Commands;
	};

	void SampleFrame(float DeltaTime);
	void LogWindow(const TCHAR* Label, const FZSCPerfWindow& Window);
	void StartSegment(int32 Index);
	void FinishBenchmark();
	void RunCommands(const TCHAR* Commands);
	void SweepCameras(float DeltaTime);
	FString DescribeSetup() const;

	bool bPeriodic = false;
	bool bBenchmark = false;
	float PeriodSeconds = 10.f;
	FZSCPerfWindow Periodic;

	int32 Segment = -1;
	float SegmentTime = 0.f;
	FZSCPerfWindow SegmentWindow;
	TArray<FString> CsvRows;
	TArray<FString> SummaryLines;

	static const FSegment Segments[];
	static const int32 NumSegments;
};
