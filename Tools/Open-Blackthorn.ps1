# Run from a Windows checkout with Unreal Editor closed.
[CmdletBinding()]
param(
    [string]$EngineRoot = "$env:USERPROFILE\Epic Games\UE_5.9",
    [ValidatePattern('^BlackthornHollow(_[A-Za-z0-9]+)?$')]
    [string]$Folder = 'BlackthornHollow_Hearth'
)

$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $Root 'Bastionfall.uproject'
$Build = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$Editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$Generator = Join-Path $PSScriptRoot 'Blackthorn\generate.py'
$Destination = Join-Path $Root "Content\$Folder"
$MapFile = Join-Path $Destination 'L_BlackthornHollow.umap'
$Map = "/Game/$Folder/L_BlackthornHollow"
$Pending = Join-Path $Root "Saved\$Folder.pending"
$Log = Join-Path $Root 'Saved\Logs\Bastionfall.log'

foreach ($File in @($Project, $Build, $Editor, $Generator)) {
    if (-not (Test-Path -LiteralPath $File -PathType Leaf)) {
        throw "Missing $File. Check the repository path and -EngineRoot."
    }
}
if (Get-Process -Name UnrealEditor -ErrorAction SilentlyContinue) {
    throw 'Save your work and close Unreal Editor before building Bastionfall.'
}
if ((Test-Path -LiteralPath $Destination) -and
    ((Test-Path -LiteralPath $Pending) -or -not (Test-Path -LiteralPath $MapFile -PathType Leaf))) {
    throw "Incomplete or occupied folder $Destination. Use a fresh name such as -Folder BlackthornHollow_Hearth2. See $Log."
}

Write-Host 'Building BastionfallEditor Win64 Development...'
& $Build BastionfallEditor Win64 Development "-Project=$Project" -WaitMutex
if ($LASTEXITCODE -ne 0) {
    throw "Build failed ($LASTEXITCODE). Fix the first compiler error before opening the level."
}

$Sources = @(Get-ChildItem -LiteralPath (Join-Path $Root 'Audio') -Filter '*.wav')
if ($Sources.Count -lt 36) { throw 'Incomplete Blackthorn audio sources.' }
function Get-MissingSounds {
    $Sources | Where-Object { -not (Test-Path -LiteralPath (Join-Path $Root ("Content\BlackthornAudio\" + $_.BaseName + ".uasset"))) }
}
if (Get-MissingSounds) {
    Write-Host 'Importing Blackthorn music and sound effects...'
    $Importer = Join-Path $PSScriptRoot 'Blackthorn\import_audio.py'
    $Options = '"{0}" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -nosplash -nosound -ExecutePythonScript="{1}"' -f $Project, $Importer
    $ImportProcess = Start-Process -FilePath $Editor -ArgumentList $Options -PassThru
    $null = $ImportProcess.Handle
    $ImportProcess.WaitForExit()
    if ($ImportProcess.ExitCode -ne 0 -or (Get-MissingSounds)) {
        throw "Audio import failed. See $Log for LogPython errors."
    }
}

# Residents are independent of the level bake, including on existing Vale saves.
$Residents = @(Get-ChildItem -LiteralPath (Join-Path $Root 'Art\Blackthorn\Residents') -Filter 'BH_*.fbx')
if ($Residents.Count -ne 12) { throw 'Expected 12 Blackthorn resident FBX files. Check your checkout.' }
function Get-PendingResidents {
    foreach ($Source in $Residents) {
        $Package = Join-Path $Root ("Content\BlackthornResidents\RigV2\" + $Source.BaseName + ".uasset")
        $Skeleton = Join-Path $Root ("Content\BlackthornResidents\RigV2\" + $Source.BaseName + "_Skeleton.uasset")
        if (-not (Test-Path -LiteralPath $Skeleton) -or -not (Test-Path -LiteralPath $Package) -or
            (Get-Item -LiteralPath $Package).LastWriteTimeUtc -lt $Source.LastWriteTimeUtc) {
            $Source
        }
    }
}
if (Get-PendingResidents) {
    Write-Host 'Importing Blackthorn residents...'
    $Importer = Join-Path $PSScriptRoot 'Blackthorn\import_residents.py'
    $Options = '"{0}" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -nosplash -nosound -ExecutePythonScript="{1}"' -f $Project, $Importer
    $ImportProcess = Start-Process -FilePath $Editor -ArgumentList $Options -PassThru
    $null = $ImportProcess.Handle
    $ImportProcess.WaitForExit()
    if ($ImportProcess.ExitCode -ne 0 -or (Get-PendingResidents)) {
        throw "Resident import failed. See $Log for LogPython errors."
    }
}

if (-not (Test-Path -LiteralPath $MapFile -PathType Leaf)) {
    Write-Host "Creating $Map. Wait for the automated editor to finish."
    New-Item -ItemType Directory -Path (Split-Path -Parent $Pending) -Force | Out-Null
    Set-Content -LiteralPath $Pending -Value $Map
    $PreviousFolder = $env:BASTIONFALL_HOLLOW
    try {
        $env:BASTIONFALL_HOLLOW = $Folder
        $Options = '"{0}" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -nosplash -nosound -ExecutePythonScript="{1}"' -f $Project, $Generator
        $Process = Start-Process -FilePath $Editor -ArgumentList $Options -PassThru
        # Wait only for the generating editor. Background engine services can outlive it.
        $null = $Process.Handle  # Retain the exit code in Windows PowerShell 5.1.
        $Process.WaitForExit()
    }
    finally {
        $env:BASTIONFALL_HOLLOW = $PreviousFolder
    }
    if ($Process.ExitCode -ne 0 -or (Test-Path -LiteralPath $Pending) -or
        -not (Test-Path -LiteralPath $MapFile -PathType Leaf)) {
        if (Test-Path -LiteralPath $Log) {
            Select-String -LiteralPath $Log -Pattern 'LogPython: Error|Traceback|Error:' | Select-Object -Last 16
        }
        throw "Unreal did not confirm level creation. See $Log. No existing level has been replaced."
    }
}

Write-Host "Opening $Map. Press Play in Selected Viewport."
Start-Process -FilePath $Editor -ArgumentList ('"{0}" {1}' -f $Project, $Map)
