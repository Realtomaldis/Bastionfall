# Start the solo prologue from a local Unreal 5.9 editor build.
[CmdletBinding()]
param([string]$EngineRoot = "$env:USERPROFILE\Epic Games\UE_5.9")

$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$Project = Join-Path $Root 'Bastionfall.uproject'
$Map = '/Game/BlackthornHollow_Story/L_FirstLight'
foreach ($Path in @($Editor, $Project, (Join-Path $Root 'Content\BlackthornHollow_Story\L_FirstLight.umap'),
    (Join-Path $Root 'Content\Movies\FirstLight.mp4'), (Join-Path $Root 'Binaries\Win64\UnrealEditor-Bastionfall.dll'))) {
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { throw "Missing $Path" }
}
Start-Process -FilePath $Editor -WorkingDirectory $Root -ArgumentList @(
    ('"' + $Project + '"'), $Map, '-game', '-NoSplash', '-windowed', '-ResX=1600', '-ResY=900')

