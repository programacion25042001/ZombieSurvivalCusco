// Zombie Survival Cusco - cabecera del módulo principal.

#pragma once

#include "CoreMinimal.h"

/** Categoría de log principal del proyecto. Uso: UE_LOG(LogZSC, Log, TEXT("...")); */
DECLARE_LOG_CATEGORY_EXTERN(LogZSC, Log, All);

namespace ZSC
{
	/** Jugadores locales soportados por la arquitectura (la Fase 3 habilita 2; el diseño admite hasta 4). */
	inline constexpr int32 MaxLocalPlayers = 4;
}
