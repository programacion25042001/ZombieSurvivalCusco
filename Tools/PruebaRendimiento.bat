@echo off
rem Zombie Survival Cusco - prueba de rendimiento automática (Fase 11).
rem Uso: PruebaRendimiento.bat [jugadores] [ancho] [alto]     (por defecto: 2 1280 720)
rem Recorre día, noche, lluvia y combate (unos 2,5 min), escribe el resumen en el registro
rem (Saved\Logs\Rendimiento_ZSC.log, líneas "Rendimiento [...]") y el CSV en Saved\Benchmarks, y se cierra.
setlocal
if "%UE_ROOT%"=="" set "UE_ROOT=D:\Epic Games\UE_5.8"
set "PROJ=%~dp0..\ZombieSurvivalCusco.uproject"
set "J=%~1" & if "%~1"=="" set "J=2"
set "W=%~2" & if "%~2"=="" set "W=1280"
set "H=%~3" & if "%~3"=="" set "H=720"
"%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJ%" "/Game/ZombieSurvivalCusco/Maps/L_Cusco_Centro?Jugadores=%J%?Control=teclado" -game -windowed -ResX=%W% -ResY=%H% -nosplash -ZSCBench -log=Rendimiento_ZSC.log
