param([string]$EngineRoot = 'D:\Program Files\UE_5.8')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& $editor "$projectRoot\testik.uproject" -run=SetupDashboard -Verify -unattended -nop4 -NullRHI -DDC=InstalledNoZenLocalFallback "-LocalDataCachePath=$projectRoot\DerivedDataCache" "-abslog=$projectRoot\Saved\Logs\AssignmentVerification.log"
if ($LASTEXITCODE -ne 0) { throw 'Assignment verification failed. See Saved/Logs/AssignmentVerification.log.' }
