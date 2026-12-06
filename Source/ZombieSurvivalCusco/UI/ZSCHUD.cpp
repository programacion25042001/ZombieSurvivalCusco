// Zombie Survival Cusco - HUD provisional de cada jugador.

#include "ZSCHUD.h"
#include "ZSCCharacter.h"
#include "ZSCWeapon.h"
#include "ZSCWeaponComponent.h"
#include "ZSCSurvivalComponent.h"
#include "ZSCInventoryComponent.h"
#include "ZSCMissionDirector.h"
#include "ZSCPlayerController.h"
#include "ZSCCharacterProfiles.h"
#include "ZSCUIStyle.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"

void AZSCHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}
	DrawGameplay();
	DrawPauseMenu(FMath::Max(0.6f, Canvas->ClipY / 1080.f * 1.6f));
}

void AZSCHUD::DrawGameplay()
{

	const AZSCCharacter* Character = Cast<AZSCCharacter>(GetOwningPawn());
	if (!Character)
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float UIScale = FMath::Max(0.6f, H / 1080.f * 1.6f); // en pantalla dividida cada mitad es más baja

	if (Character->IsDead())
	{
		DrawTextShadowed(TEXT("HAS CAÍDO"), W * 0.5f - 60.f * UIScale, H * 0.45f, FLinearColor(0.9f, 0.1f, 0.1f), 1.6f * UIScale);
		if (const AZSCMissionDirector* Director = AZSCMissionDirector::Get(this))
		{
			const float Remaining = Director->GetRespawnRemaining(GetOwningPlayerController());
			if (Remaining >= 0.f && Director->HasActiveMission())
			{
				DrawTextShadowed(FString::Printf(TEXT("Reapareces en %d s si tu compañero sigue en pie"), FMath::CeilToInt(Remaining)),
					W * 0.5f - 190.f * UIScale, H * 0.45f + 40.f * UIScale, FLinearColor(1.f, 0.85f, 0.6f), 0.9f * UIScale);
			}
		}
		DrawBanner(UIScale);
		return;
	}

	DrawDamageFlash(Character);
	DrawTeammateMarkers(Character, UIScale);
	DrawTeamStatus(Character, UIScale);
	DrawMission(Character, UIScale);

	const UZSCWeaponComponent* Weapons = Character->GetWeaponComponent();
	const AZSCWeapon* Weapon = Weapons ? Weapons->GetCurrentWeapon() : nullptr;

	// --- Mira: separación proporcional a la dispersión del arma ---
	if (Weapon)
	{
		const float Spread = Weapons->GetCurrentSpread(Character->IsAiming());
		const UCameraComponent* Camera = Character->GetFollowCamera();
		const float FOV = Camera ? Camera->FieldOfView : 90.f;
		const float Gap = FMath::Tan(FMath::DegreesToRadians(Spread)) / FMath::Tan(FMath::DegreesToRadians(FOV * 0.5f)) * (W * 0.5f);
		const FLinearColor CrossColor = Weapon->GetAmmoInMagazine() > 0 ? FLinearColor(1.f, 1.f, 1.f, 0.85f) : FLinearColor(1.f, 0.2f, 0.2f, 0.85f);
		DrawCrosshair(W * 0.5f, H * 0.5f, FMath::Clamp(Gap, 3.f, W * 0.2f), CrossColor);
	}

	// --- Abajo a la derecha: arma y munición ---
	const float Right = W - 230.f * UIScale;
	const float Bottom = H - 70.f * UIScale;
	if (Weapon)
	{
		const EZSCWeaponType Type = Weapon->GetWeaponType();
		DrawTextShadowed(ZSCWeaponTypeName(Type), Right, Bottom - 28.f * UIScale, FLinearColor(0.9f, 0.85f, 0.6f), 1.1f * UIScale);
		const int32 Mag = Weapon->GetAmmoInMagazine();
		const FLinearColor AmmoColor = Mag == 0 ? FLinearColor(1.f, 0.2f, 0.2f)
			: (Mag <= Weapon->GetStats().MagazineSize / 4 ? FLinearColor(1.f, 0.7f, 0.2f) : FLinearColor::White);
		DrawTextShadowed(FString::Printf(TEXT("%d / %d"), Mag, Weapons->GetReserveAmmo(Type)), Right, Bottom, AmmoColor, 1.5f * UIScale);
		if (Weapons->IsReloading())
		{
			DrawTextShadowed(TEXT("Recargando..."), W * 0.5f - 50.f * UIScale, H * 0.5f + 40.f * UIScale, FLinearColor(1.f, 0.8f, 0.3f), 1.f * UIScale);
		}
		else if (Mag == 0)
		{
			DrawTextShadowed(Weapons->GetReserveAmmo(Type) > 0 ? TEXT("Recarga") : TEXT("Sin munición"),
				W * 0.5f - 45.f * UIScale, H * 0.5f + 40.f * UIScale, FLinearColor(1.f, 0.3f, 0.3f), 1.f * UIScale);
		}
	}

	// --- Abajo a la izquierda: salud, resistencia, hambre y sed ---
	if (const UZSCSurvivalComponent* Survival = Character->GetSurvivalComponent())
	{
		const float Time = GetWorld()->GetTimeSeconds();
		const bool bBlink = FMath::Fmod(Time, 1.f) < 0.5f;
		const float BarX = 30.f * UIScale;
		const float BarW = 190.f * UIScale;
		const float BarH = 11.f * UIScale;
		const float Gap = 20.f * UIScale;
		float Y = H - 30.f * UIScale - 4.f * Gap;

		const float HealthPct = Survival->GetHealth() / Survival->GetMaxHealth();
		const FLinearColor HealthColor = FLinearColor::LerpUsingHSV(FLinearColor(0.9f, 0.1f, 0.1f), FLinearColor(0.2f, 0.85f, 0.3f), HealthPct);
		DrawBar(TEXT("Salud"), BarX, Y, BarW, BarH, HealthPct, HealthColor, UIScale);
		Y += Gap;
		DrawBar(Survival->IsExhausted() ? TEXT("Agotado") : TEXT("Resistencia"), BarX, Y, BarW, BarH, Survival->GetStamina() / Survival->GetMaxStamina(),
			Survival->IsExhausted() ? FLinearColor(0.6f, 0.45f, 0.1f) : FLinearColor(0.95f, 0.85f, 0.2f), UIScale);
		Y += Gap;
		const bool bHungry = Survival->GetHunger() < UZSCSurvivalComponent::LowNeedThreshold;
		DrawBar(bHungry ? TEXT("Hambre") : TEXT("Comida"), BarX, Y, BarW, BarH, Survival->GetHunger() / 100.f,
			bHungry && bBlink ? FLinearColor(1.f, 0.2f, 0.1f) : FLinearColor(0.9f, 0.5f, 0.1f), UIScale);
		Y += Gap;
		const bool bThirsty = Survival->GetThirst() < UZSCSurvivalComponent::LowNeedThreshold;
		DrawBar(bThirsty ? TEXT("Sed") : TEXT("Agua"), BarX, Y, BarW, BarH, Survival->GetThirst() / 100.f,
			bThirsty && bBlink ? FLinearColor(1.f, 0.2f, 0.1f) : FLinearColor(0.2f, 0.55f, 1.f), UIScale);
	}

	// --- Encima de las barras: inventario ---
	if (const UZSCInventoryComponent* Inventory = Character->GetInventoryComponent())
	{
		const TArray<FZSCInventorySlot>& Slots = Inventory->GetSlots();
		const float SlotW = 54.f * UIScale;
		const float SlotH = 38.f * UIScale;
		const float Spacing = 4.f * UIScale;
		const float StartX = 30.f * UIScale;
		// Las cuatro barras ocupan desde H - 30 - 4*20 hasta abajo.
		const float SlotY = H - 30.f * UIScale - 4.f * 20.f * UIScale - SlotH - 14.f * UIScale;
		for (int32 Index = 0; Index < Slots.Num(); ++Index)
		{
			const FZSCInventorySlot& Slot = Slots[Index];
			const float X = StartX + Index * (SlotW + Spacing);
			const bool bSelected = Index == Inventory->GetSelectedIndex() && !Slot.IsEmpty();
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f), X, SlotY, SlotW, SlotH);
			if (bSelected)
			{
				const FLinearColor Sel(1.f, 0.9f, 0.4f, 0.95f);
				const float T = 2.f;
				DrawRect(Sel, X, SlotY, SlotW, T);
				DrawRect(Sel, X, SlotY + SlotH - T, SlotW, T);
				DrawRect(Sel, X, SlotY, T, SlotH);
				DrawRect(Sel, X + SlotW - T, SlotY, T, SlotH);
			}
			if (!Slot.IsEmpty())
			{
				const FZSCItemInfo& Info = ZSC::GetItemInfo(Slot.Type);
				DrawRect(Info.Color, X + 4.f * UIScale, SlotY + 4.f * UIScale, 8.f * UIScale, SlotH - 8.f * UIScale);
				DrawTextShadowed(FString(Info.Name).Left(6), X + 15.f * UIScale, SlotY + 3.f * UIScale, FLinearColor::White, 0.58f * UIScale);
				DrawTextShadowed(FString::Printf(TEXT("x%d"), Slot.Count), X + 15.f * UIScale, SlotY + 19.f * UIScale, FLinearColor(0.85f, 0.85f, 0.85f), 0.75f * UIScale);
			}
		}
		// Nombre del objeto seleccionado encima de la fila.
		if (Slots.IsValidIndex(Inventory->GetSelectedIndex()) && !Slots[Inventory->GetSelectedIndex()].IsEmpty())
		{
			DrawTextShadowed(ZSC::GetItemInfo(Slots[Inventory->GetSelectedIndex()].Type).Name, StartX, SlotY - 20.f * UIScale,
				FLinearColor(1.f, 0.9f, 0.5f), 0.8f * UIScale);
		}

		// Uso en curso: barra en el centro.
		if (Inventory->IsUsingItem())
		{
			const float UseW = 160.f * UIScale;
			const float UseX = W * 0.5f - UseW * 0.5f;
			const float UseY = H * 0.5f + 95.f * UIScale;
			DrawTextShadowed(FString::Printf(TEXT("Usando %s..."), ZSC::GetItemInfo(Inventory->GetUsingType()).Name), UseX, UseY - 20.f * UIScale,
				FLinearColor(0.7f, 1.f, 0.7f), 0.8f * UIScale);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), UseX, UseY, UseW, 8.f * UIScale);
			DrawRect(FLinearColor(0.4f, 0.95f, 0.4f), UseX, UseY, UseW * Inventory->GetUseProgress(), 8.f * UIScale);
		}

		// Aviso reciente (recoger, usar, dar...): visible 2,5 s.
		const float Age = Inventory->GetMessageAge();
		if (!Inventory->GetLastMessage().IsEmpty() && Age < 2.5f)
		{
			const float Alpha = FMath::Clamp((2.5f - Age) / 0.5f, 0.f, 1.f);
			DrawTextShadowed(Inventory->GetLastMessage(), W * 0.5f - 80.f * UIScale, H * 0.3f, FLinearColor(1.f, 1.f, 1.f, Alpha), 1.f * UIScale);
		}
	}
}

void AZSCHUD::DrawMission(const AZSCCharacter* Character, float UIScale)
{
	const AZSCMissionDirector* Director = AZSCMissionDirector::Get(this);
	if (!Director)
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;

	// --- Arriba a la izquierda: misión y objetivo ---
	if (Director->HasActiveMission())
	{
		const float X = 24.f * UIScale;
		const float Y = 20.f * UIScale;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.4f), X - 8.f * UIScale, Y - 6.f * UIScale, 470.f * UIScale, 52.f * UIScale);
		DrawRect(FLinearColor(1.f, 0.75f, 0.2f, 0.9f), X - 8.f * UIScale, Y - 6.f * UIScale, 3.f * UIScale, 52.f * UIScale);
		DrawTextShadowed(Director->GetMissionTitle(), X, Y, FLinearColor(1.f, 0.8f, 0.35f), 0.8f * UIScale);
		DrawTextShadowed(Director->GetObjectiveText(), X, Y + 20.f * UIScale, FLinearColor::White, 0.75f * UIScale);
	}

	// --- Indicador del objetivo: en pantalla si se ve, si no en el borde hacia donde está ---
	FVector Target;
	APlayerController* PC = GetOwningPlayerController();
	if (PC && Director->GetObjectiveLocation(Character->GetActorLocation(), Target))
	{
		FVector ViewLocation;
		FRotator ViewRotation;
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
		const FVector Aim = Target + FVector(0.f, 0.f, 150.f);
		const FVector Local = ViewRotation.UnrotateVector(Aim - ViewLocation);
		const float Margin = 40.f * UIScale;
		FVector2D Screen = FVector2D::ZeroVector;
		bool bOnScreen = false;
		if (Local.X > 10.f)
		{
			const FVector Projected = Project(Aim);
			Screen = FVector2D(Projected.X, Projected.Y);
			bOnScreen = Screen.X > Margin && Screen.X < W - Margin && Screen.Y > Margin && Screen.Y < H - Margin;
		}
		if (!bOnScreen)
		{
			// Dirección en la pantalla según la posición relativa a la cámara (detrás: abajo).
			FVector2D Dir(Local.Y, -Local.Z);
			if (Local.X <= 10.f && Dir.SizeSquared() < 1.f)
			{
				Dir = FVector2D(0.f, 1.f);
			}
			Dir.Normalize();
			const FVector2D Center(W * 0.5f, H * 0.5f);
			const float ScaleX = Dir.X != 0.f ? (W * 0.5f - Margin) / FMath::Abs(Dir.X) : TNumericLimits<float>::Max();
			const float ScaleY = Dir.Y != 0.f ? (H * 0.5f - Margin) / FMath::Abs(Dir.Y) : TNumericLimits<float>::Max();
			Screen = Center + Dir * FMath::Min(ScaleX, ScaleY);
		}
		const float Size = (bOnScreen ? 10.f : 13.f) * UIScale;
		const FLinearColor Gold(1.f, 0.75f, 0.2f, 0.95f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), Screen.X - Size - 2.f, Screen.Y - Size - 2.f, Size * 2.f + 4.f, Size * 2.f + 4.f);
		DrawRect(Gold, Screen.X - Size, Screen.Y - Size, Size * 2.f, Size * 2.f);
		const int32 Meters = FMath::RoundToInt(FVector::Dist(Character->GetActorLocation(), Target) / 100.f);
		DrawTextShadowed(FString::Printf(TEXT("%d m"), Meters), Screen.X - 14.f * UIScale, Screen.Y + Size + 2.f * UIScale, Gold, 0.7f * UIScale);
	}

	DrawBanner(UIScale);
}

void AZSCHUD::DrawBanner(float UIScale)
{
	const AZSCMissionDirector* Director = AZSCMissionDirector::Get(this);
	if (!Director || Director->GetBanner().IsEmpty())
	{
		return;
	}
	const float Age = Director->GetBannerAge();
	const float Duration = Director->GetBannerDuration();
	if (Age < 0.f || Age > Duration)
	{
		return;
	}
	const float Alpha = FMath::Clamp(FMath::Min(Age / 0.3f, (Duration - Age) / 0.6f), 0.f, 1.f);
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float Y = H * 0.16f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f * Alpha), 0.f, Y - 10.f * UIScale, W, 66.f * UIScale);

	UFont* Font = GEngine ? GEngine->GetLargeFont() : nullptr;
	float TitleW = 0.f, TitleH = 0.f, SubW = 0.f, SubH = 0.f;
	GetTextSize(Director->GetBanner(), TitleW, TitleH, Font, 1.2f * UIScale);
	GetTextSize(Director->GetBannerSubtitle(), SubW, SubH, Font, 0.72f * UIScale);
	DrawTextShadowed(Director->GetBanner(), (W - TitleW) * 0.5f, Y, FLinearColor(1.f, 0.8f, 0.3f, Alpha), 1.2f * UIScale);
	// Subtítulo largo: se reduce para que quepa en la mitad de pantalla.
	const float SubScale = SubW > W - 20.f ? 0.72f * UIScale * (W - 20.f) / SubW : 0.72f * UIScale;
	GetTextSize(Director->GetBannerSubtitle(), SubW, SubH, Font, SubScale);
	DrawTextShadowed(Director->GetBannerSubtitle(), (W - SubW) * 0.5f, Y + 32.f * UIScale, FLinearColor(1.f, 1.f, 1.f, Alpha), SubScale);
}

void AZSCHUD::DrawBar(const TCHAR* Label, float X, float Y, float Width, float Height, float Pct, const FLinearColor& Color, float UIScale)
{
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), X, Y, Width, Height);
	DrawRect(Color, X + 1.f, Y + 1.f, (Width - 2.f) * FMath::Clamp(Pct, 0.f, 1.f), Height - 2.f);
	DrawTextShadowed(Label, X + Width + 8.f * UIScale, Y - 3.f * UIScale, Color, 0.7f * UIScale);
}

void AZSCHUD::DrawCrosshair(float CenterX, float CenterY, float GapPixels, const FLinearColor& Color)
{
	const float Len = 9.f;
	const float Thick = 2.f;
	DrawRect(Color, CenterX - Thick * 0.5f, CenterY - GapPixels - Len, Thick, Len);
	DrawRect(Color, CenterX - Thick * 0.5f, CenterY + GapPixels, Thick, Len);
	DrawRect(Color, CenterX - GapPixels - Len, CenterY - Thick * 0.5f, Len, Thick);
	DrawRect(Color, CenterX + GapPixels, CenterY - Thick * 0.5f, Len, Thick);
	DrawRect(Color, CenterX - 1.f, CenterY - 1.f, 2.f, 2.f);
}

void AZSCHUD::DrawTextShadowed(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale)
{
	UFont* Font = GEngine ? GEngine->GetLargeFont() : nullptr;
	DrawText(Text, FLinearColor(0.f, 0.f, 0.f, 0.8f), X + 2.f, Y + 2.f, Font, Scale);
	DrawText(Text, Color, X, Y, Font, Scale);
}

// ---------- Fase 10 ----------

void AZSCHUD::DrawTeamStatus(const AZSCCharacter* Self, float UIScale)
{
	const int32 NumPlayers = UGameplayStatics::GetNumPlayerControllers(this);
	if (NumPlayers < 2)
	{
		return;
	}
	const AZSCMissionDirector* Director = AZSCMissionDirector::Get(this);
	const float RowH = 30.f * UIScale;
	const float PanelW = 300.f * UIScale;
	const float X = Canvas->ClipX - PanelW - 12.f * UIScale;
	float Y = 12.f * UIScale;
	ZSCUI::Panel(this, X, Y, PanelW, RowH * NumPlayers + 10.f * UIScale, 0.45f);
	Y += 5.f * UIScale;
	for (int32 Index = 0; Index < NumPlayers; ++Index)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, Index);
		const AZSCCharacter* Player = PC ? Cast<AZSCCharacter>(PC->GetPawn()) : nullptr;
		const int32 Number = Index + 1;
		const FLinearColor Color = ZSCProfiles::PlayerColor(Number);
		DrawRect(Color, X + 6.f * UIScale, Y + 4.f * UIScale, 4.f * UIScale, RowH - 8.f * UIScale);
		const FString Name = Player ? Player->GetCharacterName() : FString(TEXT("—"));
		ZSCUI::Text(this, FString::Printf(TEXT("J%d %s"), Number, *Name), X + 16.f * UIScale, Y + 2.f * UIScale,
			Player == Self ? FLinearColor::White : ZSCUI::TextDim, 0.8f * UIScale);
		const float BarX = X + PanelW * 0.62f;
		const float BarW = PanelW * 0.34f;
		if (!Player || Player->IsDead())
		{
			const float Remaining = Director ? Director->GetRespawnRemaining(PC) : -1.f;
			const FString State = Remaining >= 0.f ? FString::Printf(TEXT("Caído %ds"), FMath::CeilToInt(Remaining)) : FString(TEXT("Caído"));
			ZSCUI::Text(this, State, BarX, Y + 2.f * UIScale, FLinearColor(1.f, 0.3f, 0.25f), 0.8f * UIScale);
		}
		else if (const UZSCSurvivalComponent* Survival = Player->GetSurvivalComponent())
		{
			const float Pct = Survival->GetHealth() / Survival->GetMaxHealth();
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), BarX, Y + 8.f * UIScale, BarW, 8.f * UIScale);
			DrawRect(FLinearColor::LerpUsingHSV(FLinearColor(0.9f, 0.1f, 0.1f), FLinearColor(0.2f, 0.85f, 0.3f), Pct),
				BarX, Y + 8.f * UIScale, BarW * Pct, 8.f * UIScale);
		}
		Y += RowH;
	}
}

void AZSCHUD::DrawTeammateMarkers(const AZSCCharacter* Self, float UIScale)
{
	for (int32 Index = 0; Index < UGameplayStatics::GetNumPlayerControllers(this); ++Index)
	{
		const APlayerController* PC = UGameplayStatics::GetPlayerController(this, Index);
		const AZSCCharacter* Mate = PC ? Cast<AZSCCharacter>(PC->GetPawn()) : nullptr;
		if (!Mate || Mate == Self)
		{
			continue;
		}
		const FVector Screen = Project(Mate->GetActorLocation() + FVector(0.f, 0.f, 115.f));
		if (Screen.Z <= 0.f || Screen.X < 0.f || Screen.Y < 0.f || Screen.X > Canvas->ClipX || Screen.Y > Canvas->ClipY)
		{
			continue;
		}
		const int32 Number = Index + 1;
		const FString Tag = Mate->IsDead() ? FString::Printf(TEXT("J%d  CAÍDO"), Number) : FString::Printf(TEXT("J%d  %s"), Number, *Mate->GetCharacterName());
		const FVector2D Size = ZSCUI::Measure(this, Tag, 0.75f * UIScale);
		const FLinearColor Color = Mate->IsDead() ? FLinearColor(1.f, 0.3f, 0.25f) : ZSCProfiles::PlayerColor(Number);
		ZSCUI::Text(this, Tag, Screen.X - Size.X * 0.5f, Screen.Y - Size.Y - 8.f * UIScale, Color, 0.75f * UIScale);
		if (const UZSCSurvivalComponent* Survival = Mate->GetSurvivalComponent(); Survival && !Mate->IsDead())
		{
			const float W = 50.f * UIScale;
			const float Pct = Survival->GetHealth() / Survival->GetMaxHealth();
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), Screen.X - W * 0.5f, Screen.Y - 6.f * UIScale, W, 4.f * UIScale);
			DrawRect(Color, Screen.X - W * 0.5f, Screen.Y - 6.f * UIScale, W * Pct, 4.f * UIScale);
		}
	}
}

void AZSCHUD::DrawDamageFlash(const AZSCCharacter* Self)
{
	const UZSCSurvivalComponent* Survival = Self->GetSurvivalComponent();
	if (!Survival)
	{
		return;
	}
	const float Now = GetWorld()->GetRealTimeSeconds();
	const float Health = Survival->GetHealth();
	if (LastHealth >= 0.f && Health < LastHealth - 0.5f)
	{
		DamageFlashTime = Now;
	}
	LastHealth = Health;

	float Alpha = FMath::Max(0.f, 1.f - (Now - DamageFlashTime) / 0.7f) * 0.5f;
	const float Pct = Health / Survival->GetMaxHealth();
	if (Pct < 0.3f)
	{
		// Pulso lento con poca salud.
		Alpha = FMath::Max(Alpha, (0.3f - Pct) / 0.3f * (0.2f + 0.15f * FMath::Sin(Now * 4.f)));
	}
	if (Alpha <= 0.01f)
	{
		return;
	}
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	const int32 Steps = 6;
	for (int32 Step = 0; Step < Steps; ++Step)
	{
		const float T = W * 0.025f * (Step + 1);
		const FLinearColor Color(0.6f, 0.f, 0.f, Alpha / Steps * (Steps - Step) / Steps * 2.f);
		DrawRect(Color, 0.f, 0.f, T, H);
		DrawRect(Color, W - T, 0.f, T, H);
		DrawRect(Color, 0.f, 0.f, W, T * 0.6f);
		DrawRect(Color, 0.f, H - T * 0.6f, W, T * 0.6f);
	}
}

void AZSCHUD::DrawPauseMenu(float UIScale)
{
	// ¿Quién tiene abierto el menú de pausa?
	const AZSCPlayerController* Opener = nullptr;
	int32 OpenerNumber = 0;
	for (int32 Index = 0; Index < UGameplayStatics::GetNumPlayerControllers(this); ++Index)
	{
		const AZSCPlayerController* PC = Cast<AZSCPlayerController>(UGameplayStatics::GetPlayerController(this, Index));
		if (PC && PC->IsPauseMenuOpen())
		{
			Opener = PC;
			OpenerNumber = Index + 1;
			break;
		}
	}
	if (!Opener)
	{
		return;
	}
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), 0.f, 0.f, W, H);
	const float S = UIScale / 1.6f;
	if (Opener != GetOwningPlayerController())
	{
		const FString Text = FString::Printf(TEXT("PAUSA  (menú del Jugador %d)"), OpenerNumber);
		const FVector2D Size = ZSCUI::Measure(this, Text, 1.1f * S);
		ZSCUI::Text(this, Text, (W - Size.X) * 0.5f, H * 0.45f, ZSCUI::Gold, 1.1f * S);
		return;
	}
	AZSCPlayerController* MenuOwner = Cast<AZSCPlayerController>(GetOwningPlayerController());
	const float PanelW = FMath::Min(W * 0.9f, (Opener->IsShowingPauseControls() ? 760.f : 460.f) * S);
	const float X = (W - PanelW) * 0.5f;
	float Y = H * 0.12f;
	ZSCUI::Panel(this, X - 20.f * S, Y - 20.f * S, PanelW + 40.f * S, H * 0.78f, 0.75f);
	DrawRect(ZSCUI::Blood, X - 20.f * S, Y - 20.f * S, PanelW + 40.f * S, 3.f * S);
	ZSCUI::Text(this, TEXT("PAUSA"), X, Y, FLinearColor::White, 1.5f * S);
	Y += 60.f * S;
	if (Opener->IsShowingPauseControls())
	{
		Y += ZSCUI::ControlsTable(this, X, Y, PanelW, S) + 10.f * S;
		TArray<FZSCMenuItem> Back = { { TEXT("Volver") } };
		TArray<FBox2D> Rects;
		ZSCUI::MenuList(this, Back, 0, X, Y, PanelW, S, &Rects);
		MenuOwner->SetPauseItemRects(TArray<FBox2D>());
		return;
	}
	TArray<FZSCMenuItem> Items;
	for (const FString& Label : AZSCPlayerController::GetPauseItems())
	{
		Items.Add({ Label });
	}
	TArray<FBox2D> Rects;
	ZSCUI::MenuList(this, Items, Opener->GetPauseSelection(), X, Y, PanelW, S, &Rects);
	MenuOwner->SetPauseItemRects(Rects);
}
