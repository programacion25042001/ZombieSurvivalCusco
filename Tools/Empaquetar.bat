@echo off
rem Zombie Survival Cusco - crea el ejecutable para Windows (Fase 12).
rem Uso: Empaquetar.bat [Shipping|Development]   (por defecto: Shipping)
rem Resultado: ..\..\Ejecutable\Windows\ZombieSurvivalCusco.exe  (C:\JUEGO88\Ejecutable)
rem Development guarda registro y permite la prueba de rendimiento (-ZSCBench); Shipping es la versión para jugar.
setlocal
if "%UE_ROOT%"=="" set "UE_ROOT=D:\Epic Games\UE_5.8"
set "CFG=%~1" & if "%~1"=="" set "CFG=Shipping"
set "PROJ=%~dp0..\ZombieSurvivalCusco.uproject"
set "OUT=%~dp0..\..\Ejecutable"
if /I "%CFG%"=="Development" set "OUT=%~dp0..\..\Ejecutable_Development"
set "DIST=-distribution -nodebuginfo"
if /I "%CFG%"=="Development" set "DIST="
call "%UE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%PROJ%" -platform=Win64 -clientconfig=%CFG% -build -cook -stage -pak -iostore -compressed -prereqs %DIST% -archive -archivedirectory="%OUT%" -unattended -utf8output -nop4
if errorlevel 1 (echo El empaquetado falló. & exit /b 1)
copy /Y "%~dp0..\Docs\LEEME.txt" "%OUT%\Windows\LEEME.txt" >nul
echo Listo: %OUT%\Windows\ZombieSurvivalCusco.exe
