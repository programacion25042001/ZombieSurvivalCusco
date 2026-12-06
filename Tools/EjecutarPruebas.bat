@echo off
rem Zombie Survival Cusco - pruebas automatizadas de los sistemas (Fase 11).
rem Ejecuta todas las pruebas "ZSC" sin ventana y deja el registro en Saved\Logs\Pruebas_ZSC.log.
rem Ajusta UE_ROOT si el motor está en otra carpeta.
setlocal
if "%UE_ROOT%"=="" set "UE_ROOT=D:\Epic Games\UE_5.8"
set "PROJ=%~dp0..\ZombieSurvivalCusco.uproject"
"%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJ%" -ExecCmds="Automation RunTests ZSC; Quit" -unattended -nullrhi -nosplash -nosound -log=Pruebas_ZSC.log
if %ERRORLEVEL%==0 (echo Todas las pruebas ZSC pasaron.) else (echo Hay pruebas que fallaron: revisa Saved\Logs\Pruebas_ZSC.log)
exit /b %ERRORLEVEL%
