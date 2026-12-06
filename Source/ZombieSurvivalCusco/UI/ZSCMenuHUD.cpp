// Zombie Survival Cusco - interfaz del menú principal.

#include "ZSCMenuHUD.h"
#include "ZSCMenuPlayerController.h"
#include "ZSCMenuFigure.h"
#include "ZSCCharacterProfiles.h"
#include "ZSCGameInstance.h"
#include "ZSCUIStyle.h"
#include "Engine/Canvas.h"

void AZSCMenuHUD::DrawHUD()
{
	Super::DrawHUD();
	AZSCMenuPlayerController* PC = Cast<AZSCMenuPlayerController>(GetOwningPlayerController());
	if (!Canvas || !PC)
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float S = H / 1080.f;
	const EZSCMenuScreen Screen = PC->GetScreen();
	const bool bWide = Screen == EZSCMenuScreen::Settings || Screen == EZSCMenuScreen::Controls;

	// Panel lateral oscuro con borde rojo.
	const float PanelW = (bWide ? 900.f : 620.f) * S;
	ZSCUI::Panel(this, 0.f, 0.f, PanelW, H, 0.62f);
	DrawRect(FLinearColor(ZSCUI::Blood.R, ZSCUI::Blood.G, ZSCUI::Blood.B, 0.9f), PanelW, 0.f, 3.f * S, H);

	// Título.
	const float Left = 60.f * S;
	// Las pantallas anchas (configuración, controles) tienen listas largas: cabecera compacta.
	float Y = (bWide ? 50.f : 70.f) * S;
	ZSCUI::Text(this, TEXT("ZOMBIE SURVIVAL"), Left, Y, FLinearColor(0.92f, 0.92f, 0.9f), 2.6f * S);
	Y += 70.f * S;
	ZSCUI::Text(this, TEXT("CUSCO"), Left, Y, ZSCUI::Blood, 4.6f * S);
	Y += (bWide ? 100.f : 120.f) * S;
	if (!bWide)
	{
		ZSCUI::Text(this, TEXT("Supervivencia cooperativa en la ciudad imperial"), Left, Y, ZSCUI::TextDim, 1.05f * S);
		Y += 64.f * S;
	}

	const FString Title = PC->GetScreenTitle();
	if (!Title.IsEmpty())
	{
		ZSCUI::Text(this, Title, Left, Y, ZSCUI::Gold, 1.5f * S);
		DrawRect(FLinearColor(ZSCUI::Gold.R, ZSCUI::Gold.G, ZSCUI::Gold.B, 0.5f), Left, Y + 44.f * S, PanelW - 2.f * Left, 2.f);
		Y += 56.f * S;
	}

	// Opciones.
	TArray<FZSCMenuItem> Items;
	PC->BuildItems(Items);
	TArray<FBox2D> Rects;
	const float ListW = PanelW - 2.f * Left;
	if (Screen == EZSCMenuScreen::Controls)
	{
		Y += ZSCUI::ControlsTable(this, Left, Y, ListW, S) + 18.f * S;
	}
	Y += ZSCUI::MenuList(this, Items, PC->GetSelected(), Left, Y, ListW, S, &Rects);
	PC->SetItemRects(Rects);

	// Textos de ayuda de cada pantalla.
	FString Help;
	switch (Screen)
	{
	case EZSCMenuScreen::Main:
		switch (PC->GetSelected())
		{
		case 0: Help = TEXT("Un jugador. Se puede jugar con teclado y ratón o con mando."); break;
		case 1: Help = TEXT("Pantalla dividida en esta computadora (2 a 4 jugadores)."); break;
		case 2: Help = TEXT("Elige el superviviente de cada jugador."); break;
		case 3: Help = TEXT("Sonido, gráficos, cámara y ambientación."); break;
		case 4: Help = TEXT("Teclado y ratón para el Jugador 1, mando para los demás."); break;
		default: Help = TEXT("Cerrar el juego."); break;
		}
		break;
	case EZSCMenuScreen::Multiplayer:
		Help = TEXT("Con 3 o 4 jugadores hacen falta mandos para los jugadores 2 a 4.");
		break;
	case EZSCMenuScreen::Settings:
		Help = PC->GetSelected() == 5
			? TEXT("Con 2 o más jugadores baja la resolución interna y los efectos para ganar fluidez.")
			: TEXT("Las opciones se guardan al volver. Calidad recomendada: Media.");
		break;
	default:
		break;
	}
	if (!Help.IsEmpty())
	{
		ZSCUI::Text(this, Help, Left, Y + 16.f * S, ZSCUI::TextDim, 1.0f * S);
	}

	// Personajes elegidos: nombre sobre cada figura y ficha del seleccionado.
	const UZSCGameInstance* GameInstance = UZSCGameInstance::Get(this);
	for (const AZSCMenuFigure* Figure : PC->GetFigures())
	{
		const int32 Slot = Figure ? Figure->GetPreviewSlot() : 0;
		if (Slot <= 0 || Figure->IsHidden() || !GameInstance)
		{
			continue;
		}
		const FVector Screen3 = Project(Figure->GetLabelLocation());
		if (Screen3.Z <= 0.f || Screen3.X < PanelW)
		{
			continue;
		}
		const FZSCCharacterProfile& Profile = ZSCProfiles::Get(GameInstance->GetCharacterChoice(Slot));
		const FString Line1 = FString::Printf(TEXT("J%d  %s"), Slot, Profile.Name);
		const FVector2D Size1 = ZSCUI::Measure(this, Line1, 1.2f * S);
		const FVector2D Size2 = ZSCUI::Measure(this, Profile.Role, 0.9f * S);
		ZSCUI::Text(this, Line1, Screen3.X - Size1.X * 0.5f, Screen3.Y - 56.f * S, ZSCProfiles::PlayerColor(Slot), 1.2f * S);
		ZSCUI::Text(this, Profile.Role, Screen3.X - Size2.X * 0.5f, Screen3.Y - 18.f * S, ZSCUI::TextDim, 0.9f * S);
	}
	if (Screen == EZSCMenuScreen::Characters && GameInstance)
	{
		const int32 Player = FMath::Clamp(PC->GetSelected() + 1, 1, PC->GetShownPreviews());
		const FZSCCharacterProfile& Profile = ZSCProfiles::Get(GameInstance->GetCharacterChoice(Player));
		const float BoxW = 860.f * S, BoxH = 180.f * S;
		const float BoxX = W - BoxW - 50.f * S, BoxY = H - BoxH - 90.f * S;
		ZSCUI::Panel(this, BoxX, BoxY, BoxW, BoxH, 0.7f);
		DrawRect(ZSCProfiles::PlayerColor(Player), BoxX, BoxY, 5.f * S, BoxH);
		ZSCUI::Text(this, FString::Printf(TEXT("Jugador %d: %s"), Player, Profile.Name), BoxX + 24.f * S, BoxY + 18.f * S, FLinearColor::White, 1.35f * S);
		ZSCUI::Text(this, Profile.Role, BoxX + 24.f * S, BoxY + 70.f * S, ZSCUI::Gold, 1.0f * S);
		ZSCUI::Text(this, Profile.Description, BoxX + 24.f * S, BoxY + 115.f * S, ZSCUI::TextDim, 0.95f * S);
	}

	// Pie: controles del menú y versión.
	ZSCUI::Text(this, TEXT("Flechas: elegir    Enter / A: aceptar    Esc / B: volver    Izq. / Der.: cambiar"),
		Left, H - 56.f * S, FLinearColor(0.8f, 0.8f, 0.8f, 0.85f), 0.85f * S);
	const FString Version = TEXT("v1.0");
	const FVector2D VersionSize = ZSCUI::Measure(this, Version, 0.85f * S);
	ZSCUI::Text(this, Version, W - VersionSize.X - 30.f * S, H - 56.f * S, FLinearColor(0.7f, 0.7f, 0.7f, 0.7f), 0.85f * S);
}
