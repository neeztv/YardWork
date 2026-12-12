@echo off
setlocal
chcp 65001 >nul
title Zielony Biznes - Prototyp

set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"

set "EDITOR=%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe"
set "PROJECT=%~dp0GrassGame.uproject"
set "MAP=%~dp0Content\Maps\L_Garden.umap"
set "MODULE=%~dp0Binaries\Win64\UnrealEditor-GrassGame.dll"

if not exist "%EDITOR%" (
    echo Nie znaleziono Unreal Engine 5.9.
    echo Sprawdz lokalizacje silnika w pliku UruchomGre.bat.
    pause
    exit /b 1
)

if not exist "%PROJECT%" (
    echo Nie znaleziono pliku GrassGame.uproject.
    pause
    exit /b 1
)

if not exist "%MAP%" (
    echo Mapa ogrodka nie zostala jeszcze wygenerowana.
    pause
    exit /b 1
)

if not exist "%MODULE%" (
    echo Kompilowanie projektu...
    call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" GrassGameEditor Win64 Development "-Project=%PROJECT%" -WaitMutex -MaxParallelActions=4 -NoHotReloadFromIDE
    if errorlevel 1 (
        echo Kompilacja nie powiodla sie.
        pause
        exit /b 1
    )
)

echo Uruchamianie gry Zielony Biznes...
start "" "%EDITOR%" "%PROJECT%" /Game/Maps/L_Garden -game -windowed -ResX=1920 -ResY=1080 -NoSplash -NoVSync
exit /b 0
