[CmdletBinding()]
param(
    [string]$EngineRoot = "$env:USERPROFILE\Epic Games\UE_5.9",
    [switch]$Import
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
$Inbox = Join-Path $Root 'Art\Mixamo'
New-Item -ItemType Directory -Path $Inbox -Force | Out-Null
if (-not $Import) {
    Start-Process -FilePath 'explorer.exe' -ArgumentList ('"{0}"' -f $Inbox)
    Start-Process 'https://www.mixamo.com/'
    Write-Host 'Save one character with skin as Base.fbx and clips without skin here:'
    Write-Host $Inbox
    return
}
if (Get-Process UnrealEditor -ErrorAction SilentlyContinue) { throw 'Close Unreal Editor before importing.' }
if (-not (Test-Path -LiteralPath (Join-Path $Inbox 'Base.fbx') -PathType Leaf)) { throw 'Missing Art\Mixamo\Base.fbx' }
$Script = Join-Path $PSScriptRoot 'Import-Mixamo.py'
$Options = '"{0}" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -nosplash -nosound -ExecutePythonScript="{1}"' -f $Project, $Script
$Process = Start-Process -FilePath $Editor -ArgumentList $Options -PassThru
$null = $Process.Handle
$Process.WaitForExit()
$Log = Join-Path $Root 'Saved\Logs\Bastionfall.log'
if ($Process.ExitCode -ne 0 -or -not (Select-String -LiteralPath $Log -SimpleMatch 'Mixamo import complete')) {
    throw "Check LogPython errors in $Log"
}
Select-String -LiteralPath $Log -SimpleMatch 'Mixamo import complete'
