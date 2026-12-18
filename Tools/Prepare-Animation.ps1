[CmdletBinding()]
param(
    [string]$EngineRoot = "$env:USERPROFILE\Epic Games\UE_5.9",
    [switch]$Import,
    [switch]$Retarget,
    [switch]$ApplyFootman,
    [switch]$RefreshMelee,
    [switch]$Archers,
    [switch]$Enemies,
    [switch]$Player,
    [ValidatePattern('^BlackthornHollow_[A-Za-z0-9]+$')]
    [string]$Level = 'BlackthornHollow_Reform',
    [ValidateRange(0, 99999)]
    [int]$Batch = 0
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $Root 'Bastionfall.uproject'
$Editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
if (-not (Test-Path -LiteralPath $Editor)) { throw "Check -EngineRoot. Missing $Editor" }
$Plugins = Get-ChildItem -LiteralPath (Join-Path $EngineRoot 'Engine\Plugins') -Filter '*.uplugin' -Recurse -File
foreach ($Plugin in (Get-Content -LiteralPath $Project -Raw | ConvertFrom-Json).Plugins) {
    if ($Plugin.Enabled -and $Plugin.Name -notin $Plugins.BaseName) {
        Write-Warning "Plugin descriptor not found in engine plugins for $($Plugin.Name)"
    } elseif ($Plugin.Enabled) {
        Write-Host "Found $($Plugin.Name)"
    }
}
$env:BH_ARCHERS = if ($Archers) { '1' } else { '0' }
if ($Archers) { $Retarget = $true }
if ($RefreshMelee -and ($Import -or $Retarget -or $ApplyFootman -or $Player -or $Enemies)) { throw 'Use -RefreshMelee alone.' }
$env:BH_REFRESH_MELEE = if ($RefreshMelee) { '1' } else { '0' }
if ($Enemies -and ($ApplyFootman -or $Retarget -or $Import)) { throw 'Use -Enemies alone.' }
if ($Player -and ($Enemies -or $ApplyFootman -or $Retarget -or $Import)) { throw 'Use -Player alone.' }
$env:BH_PLAYER = if ($Player) { '1' } else { '0' }
$env:BH_ENEMIES = if ($Enemies) { '1' } else { '0' }
$Inbox = Join-Path $Root 'Art\Mixamo'
New-Item -ItemType Directory -Path $Inbox -Force | Out-Null
if ($ApplyFootman -and ($Import -or $Retarget)) { throw 'Use -ApplyFootman alone.' }
if ($Retarget -and $Import) { throw 'Use -Import and -Retarget separately.' }
if (-not $Import -and -not $Retarget -and -not $ApplyFootman -and -not $Enemies -and -not $Player -and -not $RefreshMelee) {
    Start-Process -FilePath 'explorer.exe' -ArgumentList ('"{0}"' -f $Inbox)
    Start-Process 'https://www.mixamo.com/'
    Write-Host 'Save one character with skin as Base.fbx and clips without skin here:'
    Write-Host $Inbox
    return
}
if (Get-Process UnrealEditor -ErrorAction SilentlyContinue) { throw 'Close Unreal Editor before importing.' }
if ($Import -and -not (Test-Path -LiteralPath (Join-Path $Inbox 'Base.fbx') -PathType Leaf)) { throw 'Missing Art\Mixamo\Base.fbx' }
$Script = Join-Path $PSScriptRoot 'Import-Mixamo.py'
$Marker = 'Mixamo import complete'
if ($Retarget -or $ApplyFootman -or $Enemies -or $Player -or $RefreshMelee) {
    $Build = Join-Path $EngineRoot "Engine\Build\BatchFiles\Build.bat"
    & $Build BastionfallEditor Win64 Development "-Project=$Project" -WaitMutex
    if ($LASTEXITCODE -ne 0) { throw "Company editor build failed ($LASTEXITCODE)" }
    $Script = Join-Path $PSScriptRoot 'Retarget-Footman.py'
    $Marker = if ($Archers) { 'Archer gameplay ready' } else { 'Footman retarget complete' }
    $env:BH_FOOTMAN_LEVEL = $Level
    $env:BH_MIXAMO_BATCH = if ($Batch) { "$Batch" } else { '' }
}
if ($ApplyFootman -or $Enemies -or $Player -or $RefreshMelee) {
    $Script = Join-Path $PSScriptRoot 'Apply-Footman.py'
    $Marker = if ($RefreshMelee) { 'Melee refresh complete' } elseif ($Player) { 'Player gameplay ready' } elseif ($Enemies) { 'Enemy gameplay ready' } else { 'Footman gameplay ready' }
}
$Options = '"{0}" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -nosplash -nosound -ExecutePythonScript="{1}"' -f $Project, $Script
$Process = Start-Process -FilePath $Editor -ArgumentList $Options -PassThru
$null = $Process.Handle
$Process.WaitForExit()
$Log = Join-Path $Root 'Saved\Logs\Bastionfall.log'
if ($Retarget -and (Test-Path -LiteralPath $Log)) {
    Select-String -LiteralPath $Log -Pattern "(Footman|Archer) (input|modular rig)" | ForEach-Object { Write-Host $_.Line }
}
if ($Process.ExitCode -ne 0 -or -not (Select-String -LiteralPath $Log -SimpleMatch $Marker)) {
    Select-String -LiteralPath $Log -Pattern "LogPython: Error|Footman bake" | Select-Object -Last 15 | ForEach-Object { Write-Host $_.Line }
    throw "Check LogPython errors in $Log"
}
if ($Retarget) { Select-String -LiteralPath $Log -SimpleMatch "max limb error" | Select-Object -Last 3 }
Select-String -LiteralPath $Log -SimpleMatch $Marker
if ($Archers -or $ApplyFootman -or $Enemies -or $Player -or $RefreshMelee) { Select-String -LiteralPath $Log -SimpleMatch "Company soles" | Select-Object -Last 3 }
if ($Enemies) { Select-String -LiteralPath $Log -SimpleMatch "Raider stride" | ForEach-Object { Write-Host $_.Line } }
if ($RefreshMelee) {
    Select-String -LiteralPath $Log -Pattern '(Footman|Player|Waxbound|Warden) action (Cut|Reverse|StrikeAlternate|Counter) uses ' |
        ForEach-Object { Write-Host $_.Line }
}
