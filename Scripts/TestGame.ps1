param(
    [string]$EngineRoot = "$env:USERPROFILE\Epic Games\UE_5.9",
    [int]$Duration = 20
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $Root "GrassGame.uproject"
$Editor = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$Map = Join-Path $Root "Content\Maps\L_Garden.umap"
$LogDirectory = Join-Path $Root "Saved\Logs"
$LogFile = Join-Path $LogDirectory "GrassGameSmokeTest.log"

if (!(Test-Path $Editor)) {
    throw "Unreal Editor not found: $Editor"
}

if (!(Test-Path $Project)) {
    throw "Project not found: $Project"
}

if (!(Test-Path $Map)) {
    throw "Garden map missing: $Map"
}

if ($Duration -lt 5 -or $Duration -gt 300) {
    throw "Duration must be between 5 and 300 seconds"
}

New-Item -ItemType Directory -Path $LogDirectory -Force | Out-Null

$Arguments = @(
    $Project
    "/Game/Maps/L_Garden"
    "-game"
    "-windowed"
    "-ResX=1920"
    "-ResY=1080"
    "-NoVSync"
    "-NoSplash"
    "-NoSound"
    "-unattended"
    "-nop4"
    "-stdout"
    "-FullStdOutLogOutput"
    "-AbsLog=$LogFile"
    "-ExecCmds=stat fps,stat unit"
    "-BENCHMARK"
    "-BENCHMARKSECONDS=$Duration"
    "-SECONDS=$Duration"
)

& $Editor @Arguments
$Result = $LASTEXITCODE

if ($Result -ne 0) {
    throw "Game returned exit code $Result"
}

if (!(Test-Path $LogFile)) {
    throw "Smoke test did not generate a log"
}

$Log = Get-Content -LiteralPath $LogFile -Raw

$FatalPatterns = @(
    "Fatal error:",
    "Assertion failed:",
    "Unhandled Exception:",
    "Ensure condition failed:",
    "Failed to load package '/Game/",
    "Failed to find object 'Class /Script/GrassGame",
    "TravelFailure:",
    "Failed to enter /Game/Maps/L_Garden"
)

foreach ($Pattern in $FatalPatterns) {
    if ($Log.Contains($Pattern)) {
        throw "Smoke test failure: $Pattern"
    }
}

if ($Log -notmatch "Bringing World /Game/Maps/L_Garden|LoadMap.*L_Garden.*complete|Took .* seconds to LoadMap\(/Game/Maps/L_Garden") {
    throw "Unable to confirm that the garden world started"
}

Write-Output "GRASS_GAME_SMOKE_TEST_PASSED"
Write-Output "Log: $LogFile"
