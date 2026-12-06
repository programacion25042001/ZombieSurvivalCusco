// Zombie Survival Cusco - gestor de cámara por jugador.

#include "ZSCPlayerCameraManager.h"

AZSCPlayerCameraManager::AZSCPlayerCameraManager()
{
	// Límites verticales: evita que la cámara atraviese el suelo o gire por encima de la cabeza.
	ViewPitchMin = -70.f;
	ViewPitchMax = 45.f;
}
