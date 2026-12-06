// Zombie Survival Cusco - zombi 3D controlado por la IA.

#include "ZSCZombie.h"
#include "ZSCAudioSubsystem.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCAnimInstance.h"
#include "ZSCRagdoll.h"
#include "ZSCZombieAIController.h"
#include "ZSCWeaponTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

FZSCAnyZombieDiedSignature AZSCZombie::OnAnyZombieDied;

AZSCZombie::AZSCZombie()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	AIControllerClass = AZSCZombieAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 300.f, 0.f);
	Movement->MaxWalkSpeed = 90.f;
	Movement->BrakingDecelerationWalking = 1200.f;
	Movement->SetWalkableFloorAngle(50.f);
	Movement->MaxStepHeight = 45.f;
	// Evitación entre zombis (RVO) para que no se amontonen en el mismo punto.
	Movement->bUseRVOAvoidance = true;
	Movement->AvoidanceConsiderationRadius = 200.f;
	Movement->GetNavAgentPropertiesRef().bCanCrouch = false;

	// Prototipo: maniquí de Epic (Quinn; Manny para el tanque), teñido por tipo.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> QuinnMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MannyMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	if (QuinnMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMeshAsset(QuinnMesh.Object);
	}
	TankMesh = MannyMesh.Object;
	GetMesh()->SetAnimInstanceClass(UZSCAnimInstance::StaticClass());
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));
	// Rendimiento (Fase 11): fuera de cámara solo avanzan los montajes (ataques, gritos) y no la pose;
	// lejos, la animación se actualiza con menos frecuencia (Update Rate Optimizations).
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickMontagesWhenNotRendered;
	GetMesh()->bEnableUpdateRateOptimizations = true;
	// Los zombis no bloquean la cámara de los jugadores (la cámara no se pega a ellos).
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	// Disparos: la cápsula los deja pasar y la malla los recibe por hueso (cabeza = más daño).
	GetCapsuleComponent()->SetCollisionResponseToChannel(ZSC::ShotChannel, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ZSC::ShotChannel, ECR_Block);

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> Attack1(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> Attack2(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_02.MM_Attack_02"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> Scream(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_ChargedAttack.MM_ChargedAttack"));
	for (UAnimSequenceBase* Anim : { Attack1.Object, Attack2.Object })
	{
		if (Anim)
		{
			AttackAnims.Add(Anim);
		}
	}
	ScreamAnim = Scream.Object;

	Stats = FZSCZombieStats::ForType(ZombieType);
}

void AZSCZombie::SetZombieType(EZSCZombieType NewType)
{
	ZombieType = NewType;
	ApplyStats();
	ApplyAppearance();
}

void AZSCZombie::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// También en el editor: al cambiar el tipo se ve el tamaño y el color.
	ApplyStats();
	ApplyAppearance();
}

void AZSCZombie::BeginPlay()
{
	Super::BeginPlay();
	ApplyStats();
	Health = Stats.MaxHealth;
	GetWorldTimerManager().SetTimer(GroanTimer, this, &AZSCZombie::Groan, FMath::FRandRange(1.f, 8.f), false);
	GetWorldTimerManager().SetTimer(TickRateTimer, this, &AZSCZombie::UpdateTickRate, 0.5f, true, FMath::FRandRange(0.f, 0.5f));
	UE_LOG(LogZSC, Log, TEXT("%s: zombi %s listo (salud %.0f)."), *GetNameSafe(this), ZSCZombieTypeName(ZombieType), Health);
}

void AZSCZombie::ApplyStats()
{
	Stats = FZSCZombieStats::ForType(ZombieType);
	SetActorScale3D(FVector(Stats.Scale));
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = Stats.PatrolSpeed;
	Movement->RotationRate = FRotator(0.f, Stats.RotationRate, 0.f);
}

void AZSCZombie::ApplyAppearance()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (ZombieType == EZSCZombieType::Tank && TankMesh && MeshComp->GetSkeletalMeshAsset() != TankMesh)
	{
		MeshComp->SetSkeletalMeshAsset(TankMesh);
		// Los materiales dinámicos anteriores eran de la otra malla.
		MeshComp->EmptyOverrideMaterials();
	}

	// Un material dinámico por ranura con el color del tipo.
	static const FName TintParam(TEXT("Paint Tint"));
	for (int32 Index = 0; Index < MeshComp->GetNumMaterials(); ++Index)
	{
		UMaterialInterface* Material = MeshComp->GetMaterial(Index);
		UMaterialInstanceDynamic* Dynamic = Cast<UMaterialInstanceDynamic>(Material);
		if (!Dynamic && Material)
		{
			Dynamic = MeshComp->CreateDynamicMaterialInstance(Index, Material);
		}
		if (Dynamic)
		{
			Dynamic->SetVectorParameterValue(TintParam, Stats.Tint);
		}
	}
}

UZSCAnimInstance* AZSCZombie::GetZSCAnimInstance() const
{
	return GetMesh() ? Cast<UZSCAnimInstance>(GetMesh()->GetAnimInstance()) : nullptr;
}

bool AZSCZombie::IsBusy() const
{
	const UWorld* World = GetWorld();
	return World && World->GetTimeSeconds() < BusyUntil;
}

void AZSCZombie::SetChasing(bool bChasing)
{
	if (bChasing && !bIsChasing && !bIsDead)
	{
		// Gruñido al descubrir a un jugador.
		PlayVoice(EZSCSound::ZombieGroan, 1.f);
		GetWorldTimerManager().SetTimer(GroanTimer, this, &AZSCZombie::Groan, FMath::FRandRange(3.f, 6.f), false);
	}
	bIsChasing = bChasing;
	GetCharacterMovement()->MaxWalkSpeed = bChasing ? Stats.ChaseSpeed : Stats.PatrolSpeed;
	if (bChasing && CurrentTickInterval > 0.f)
	{
		UpdateTickRate(); // al perseguir, a frecuencia normal enseguida
	}
}

void AZSCZombie::UpdateTickRate()
{
	float Interval = 0.f;
	if (!bIsDead && !bIsChasing && !AttackTarget.IsValid())
	{
		float NearestSq = TNumericLimits<float>::Max();
		const int32 Players = UGameplayStatics::GetNumPlayerControllers(this);
		for (int32 Index = 0; Index < Players; ++Index)
		{
			if (const APawn* Player = UGameplayStatics::GetPlayerPawn(this, Index))
			{
				NearestSq = FMath::Min(NearestSq, float(FVector::DistSquared(Player->GetActorLocation(), GetActorLocation())));
			}
		}
		Interval = NearestSq > FMath::Square(6000.f) ? 0.25f : (NearestSq > FMath::Square(3000.f) ? 0.1f : 0.f);
	}
	if (!FMath::IsNearlyEqual(Interval, CurrentTickInterval))
	{
		CurrentTickInterval = Interval;
		GetCharacterMovement()->SetComponentTickInterval(Interval);
		GetMesh()->SetComponentTickInterval(Interval);
	}
}

void AZSCZombie::FaceLocation(const FVector& Location, float DeltaSeconds)
{
	const FVector ToTarget = (Location - GetActorLocation()).GetSafeNormal2D();
	if (ToTarget.IsNearlyZero())
	{
		return;
	}
	const FRotator Current = GetActorRotation();
	const FRotator Wanted(0.f, ToTarget.Rotation().Yaw, 0.f);
	SetActorRotation(FMath::RInterpConstantTo(Current, Wanted, DeltaSeconds, Stats.RotationRate));
}

bool AZSCZombie::TryAttack(AActor* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (bIsDead || !Target || IsBusy() || Now < NextAttackTime || AttackAnims.Num() == 0)
	{
		return false;
	}

	UAnimSequenceBase* Anim = AttackAnims[FMath::RandRange(0, AttackAnims.Num() - 1)];
	UZSCAnimInstance* AnimInstance = GetZSCAnimInstance();
	const float Duration = AnimInstance ? AnimInstance->PlayFullBody(Anim, Stats.AttackPlayRate) : 0.f;
	if (Duration <= 0.f)
	{
		return false;
	}

	AttackTarget = Target;
	PlayVoice(EZSCSound::ZombieAttack, 0.9f);
	BusyUntil = Now + Duration;
	NextAttackTime = Now + FMath::Max<double>(Duration, Stats.AttackCooldown);
	GetWorldTimerManager().SetTimer(AttackHitTimer, this, &AZSCZombie::ResolveAttackHit, FMath::Max(0.05f, Duration * AttackHitFraction), false);
	return true;
}

void AZSCZombie::ResolveAttackHit()
{
	AActor* Target = AttackTarget.Get();
	AttackTarget.Reset();
	if (bIsDead || !IsValid(Target))
	{
		return;
	}

	// El golpe acierta si el objetivo sigue cerca y delante (pudo apartarse durante el ataque).
	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	float TargetRadius = 0.f, TargetHalfHeight = 0.f;
	Target->GetSimpleCollisionCylinder(TargetRadius, TargetHalfHeight);
	const float Gap = ToTarget.Size2D() - GetCapsuleComponent()->GetScaledCapsuleRadius() - TargetRadius;
	const bool bInFront = FVector::DotProduct(ToTarget.GetSafeNormal2D(), GetActorForwardVector()) > 0.3f;
	if (Gap > Stats.AttackRange * 1.5f || !bInFront)
	{
		UE_LOG(LogZSC, Verbose, TEXT("%s: ataque fallado."), *GetNameSafe(this));
		return;
	}

	FHitResult Hit;
	UGameplayStatics::ApplyPointDamage(Target, Stats.AttackDamage, ToTarget.GetSafeNormal2D(), Hit, GetController(), this, UDamageType::StaticClass());
}

float AZSCZombie::PlayScream()
{
	UZSCAnimInstance* AnimInstance = GetZSCAnimInstance();
	const float Duration = AnimInstance ? AnimInstance->PlayFullBody(ScreamAnim, 1.f) : 0.f;
	PlayVoice(EZSCSound::ZombieScream, 1.3f);
	BusyUntil = GetWorld()->GetTimeSeconds() + Duration;
	return Duration;
}

float AZSCZombie::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead)
	{
		return 0.f;
	}
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (Applied <= 0.f)
	{
		return 0.f;
	}

	bool bFromFront = true;
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& Point = static_cast<const FPointDamageEvent&>(DamageEvent);
		bFromFront = FVector::DotProduct(Point.ShotDirection.GetSafeNormal2D(), GetActorForwardVector()) <= 0.f;
	}
	else if (DamageCauser && DamageCauser != this)
	{
		const FVector ToCauser = (DamageCauser->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		bFromFront = FVector::DotProduct(ToCauser, GetActorForwardVector()) >= 0.f;
	}

	Health = FMath::Max(0.f, Health - Applied);
	UE_LOG(LogZSC, Log, TEXT("%s (%s): recibe %.0f de daño. Salud %.0f/%.0f."), *GetNameSafe(this), ZSCZombieTypeName(ZombieType),
		Applied, Health, Stats.MaxHealth);

	// Reaccionar a quien le hizo daño (por ejemplo, un disparo desde fuera de su vista).
	APawn* InstigatorPawn = EventInstigator ? EventInstigator->GetPawn() : nullptr;
	if (AZSCZombieAIController* AI = Cast<AZSCZombieAIController>(GetController()))
	{
		AI->OnDamagedBy(InstigatorPawn);
	}

	if (Health <= 0.f)
	{
		Die(bFromFront);
	}
	else if (UZSCAnimInstance* AnimInstance = GetZSCAnimInstance())
	{
		AnimInstance->PlayHitReact(bFromFront);
	}
	return Applied;
}

void AZSCZombie::Die(bool bFromFront)
{
	bIsDead = true;
	bDiedFromFront = bFromFront;
	GetWorldTimerManager().ClearTimer(AttackHitTimer);
	GetWorldTimerManager().ClearTimer(GroanTimer);
	GetWorldTimerManager().ClearTimer(TickRateTimer);
	UpdateTickRate(); // al morir vuelve a la frecuencia normal (caída y cuerpo inerte)
	PlayVoice(EZSCSound::ZombieDeath, 0.9f);
	AttackTarget.Reset();

	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		AnimInstance->StopAllMontages(0.1f);
	}
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCharacterMovement()->SetAvoidanceEnabled(false);
	// El cuerpo no bloquea a jugadores ni a otros zombis.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

	if (AZSCZombieAIController* AI = Cast<AZSCZombieAIController>(GetController()))
	{
		AI->OnZombieDied();
	}
	SetLifeSpan(CorpseLifeSpan);

	// Tras el inicio de la animación de muerte, el cuerpo cae con física.
	FTimerHandle RagdollTimer;
	GetWorldTimerManager().SetTimer(RagdollTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { ZSC::StartRagdoll(GetMesh()); }),
		ZSC::RagdollDelay, false);

	UE_LOG(LogZSC, Log, TEXT("%s (%s): muere."), *GetNameSafe(this), ZSCZombieTypeName(ZombieType));
	OnZombieDied.Broadcast(this);
	OnAnyZombieDied.Broadcast(this);
}

void AZSCZombie::Groan()
{
	if (bIsDead)
	{
		return;
	}
	PlayVoice(EZSCSound::ZombieGroan, bIsChasing ? 0.9f : 0.55f);
	const float Delay = bIsChasing ? FMath::FRandRange(3.f, 7.f) : FMath::FRandRange(6.f, 15.f);
	GetWorldTimerManager().SetTimer(GroanTimer, this, &AZSCZombie::Groan, Delay, false);
}

void AZSCZombie::PlayVoice(EZSCSound Sound, float Volume) const
{
	const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this);
	if (!Audio)
	{
		return;
	}
	// Voz más grave en los grandes y más aguda en los rápidos.
	float Pitch = FMath::FRandRange(0.92f, 1.08f);
	switch (ZombieType)
	{
	case EZSCZombieType::Tank:   Pitch *= 0.75f; Volume *= 1.2f; break;
	case EZSCZombieType::Runner: Pitch *= 1.15f; break;
	default: break;
	}
	Audio->PlayAt(this, Sound, GetActorLocation() + FVector(0.f, 0.f, 60.f), Volume, Pitch);
}
