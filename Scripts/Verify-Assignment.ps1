param([string]$EngineRoot = $env:UE_ENGINE_ROOT)

$ErrorActionPreference = 'Stop'
if ([string]::IsNullOrWhiteSpace($EngineRoot)) {
    $candidates = @(
        (Join-Path $env:ProgramFiles 'Epic Games\UE_5.8'),
        'D:\Program Files\UE_5.8'
    )
    $EngineRoot = $candidates | Where-Object {
        Test-Path (Join-Path $_ 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe')
    } | Select-Object -First 1
}
if ([string]::IsNullOrWhiteSpace($EngineRoot)) {
    throw 'Unreal Engine not found. Pass -EngineRoot with your UE installation path.'
}
$projectRoot = Split-Path $PSScriptRoot -Parent
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
if (!(Test-Path -LiteralPath $editor -PathType Leaf)) {
    throw "UnrealEditor-Cmd.exe not found: $editor"
}
$logDirectory = Join-Path $projectRoot 'Saved\Logs'
New-Item -ItemType Directory -Force $logDirectory | Out-Null
$log = Join-Path $logDirectory 'AssignmentVerification.log'
# Require a fresh log so a previous successful run cannot mask a new failure.
if (Test-Path -LiteralPath $log) {
    Remove-Item -LiteralPath $log
}
& $editor "$projectRoot\testik.uproject" -run=SetupDashboard -Verify -unattended -nop4 -NullRHI -DDC=InstalledNoZenLocalFallback "-LocalDataCachePath=$projectRoot\DerivedDataCache" "-abslog=$log"
$exitCode = $LASTEXITCODE
if ($exitCode -ne 0) {
    throw "Assignment verification failed (exit $exitCode). See $log"
}
if (!(Test-Path -LiteralPath $log) -or !(Select-String -LiteralPath $log -Pattern 'ASSIGNMENT_VERIFICATION_FINISHED errors=0 \(' -Quiet)) {
    throw "Verification completion marker not found. See $log"
}
Write-Host "Assignment verification passed. See $log"
