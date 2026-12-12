# Zielony Biznes — instrukcja projektu

Projekt techniczny: GrassGame
Silnik: Unreal Engine 5.9
Platforma: Windows x64
Tryb: single player, offline

## 1. Wymagane środowisko

- Unreal Engine 5.9 z Templates and Feature Packs.
- Visual Studio Community 2022 z Game development with C++.
- MSVC x64 oraz Windows SDK 10.0.26100.
- Git.
- Python do skryptów pomocniczych.
- Wbudowany interpreter Python Unreal Editora do generowania assetów.

## 2. Uruchamianie prototypu

Po wygenerowaniu mapy i zakończeniu kompilacji uruchom:

`UruchomGre.bat`

Skrypt uruchamia Unreal Editor w trybie `-game`, bez głównego interfejsu edytora.
Nie jest to jeszcze samodzielny build dystrybucyjny.

Projekt edytora można otworzyć przez `GrassGame.uproject`.

## 3. Kompilacja C++

Polecenia PowerShell wykonywane z głównego folderu projektu:

```powershell
$UE = "$env:USERPROFILE\Epic Games\UE_5.9"
$Project = (Resolve-Path ".\GrassGame.uproject").Path

& "$UE\Engine\Build\BatchFiles\Build.bat" GrassGameEditor Win64 Development "-Project=$Project" -WaitMutex -MaxParallelActions=4 -NoHotReloadFromIDE
```

Jeżeli silnik znajduje się w innym katalogu, zmień wartość `$UE`.

## 4. Generowanie pierwszej mapy

Generator tworzy nową mapę i nie nadpisuje istniejącego poziomu.

```powershell
$UE = "$env:USERPROFILE\Epic Games\UE_5.9"
$Project = (Resolve-Path ".\GrassGame.uproject").Path
$Script = (Resolve-Path ".\Scripts\GenerateGarden.py").Path

& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$Project" -run=pythonscript "-script=$Script" -AllowCommandletRendering -unattended -nop4 -nosplash -NoSound -stdout
```

Do kompilacji materiałów wymagany jest aktywny renderer.
Nie używaj `-NullRHI` przy generowaniu materiałów.

Docelowa mapa: `/Game/Maps/L_Garden`.

## 5. Walidacja assetów

```powershell
$UE = "$env:USERPROFILE\Epic Games\UE_5.9"
$Project = (Resolve-Path ".\GrassGame.uproject").Path
$Script = (Resolve-Path ".\Scripts\ValidateGarden.py").Path

& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$Project" -run=pythonscript "-script=$Script" -AllowCommandletRendering -unattended -nop4 -nosplash -NoSound -stdout
```

Oczekiwany znacznik powodzenia:

`GRASS_STAGE_01_ASSET_TESTS_PASSED`

Walidacja assetów nie zastępuje testów rzeczywistej rozgrywki.

## 6. Sterowanie prototypu

| Akcja | Klawiatura i mysz | Pad Xbox |
|---|---|---|
| Ruch | WASD | Lewy analog |
| Kamera | Mysz | Prawy analog |
| Sprint | Lewy Shift | Wciśnięcie lewego analoga |
| Skok | Spacja | A |

## 7. Testy manualne etapu 0.1

- Gracz pojawia się na powierzchni ogródka.
- Postać jest widoczna i nie pozostaje w pozycji referencyjnej.
- Kamera obraca się bez przeskoków.
- Kierunek ruchu odpowiada kierunkowi kamery.
- Sprint zwiększa szybkość poruszania.
- Postać nie przechodzi przez pnie drzew i ogrodzenie.
- Kamera nie przenika przez obiekty.
- Brama umożliwia wejście i wyjście z ogródka.

## 8. Diagnostyka

Logi projektu: `Saved/Logs/`.

Zrzuty ekranu: `Saved/Screenshots/`.

W konsoli Unreal Engine można użyć:

- `stat fps` — liczba klatek na sekundę.
- `stat unit` — czasy CPU i GPU.
- `stat gpu` — koszty renderowania.
- `stat rhi` — statystyki zasobów renderera.

Docelowe 120 FPS oznacza budżet 8,33 ms na klatkę.
Wyniki należy mierzyć na działającej scenie z trawą, po rozgrzaniu shaderów.

## 9. Zasoby

Lista modeli, materiałów oraz źródeł znajduje się w `ASSETS.md`.

## 10. Wersjonowanie

Projekt ma lokalne repozytorium Git.
Pliki tymczasowe Unreal Engine i kompilatora są pomijane przez `.gitignore`.
