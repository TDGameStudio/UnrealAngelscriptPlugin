[CmdletBinding()]
param(
	[string]$Filter = "",
	[switch]$Build,
	[string]$Configuration = "Development",
	[string]$ExePath = "",
	[string]$EngineRoot = "",
	[string]$ProjectFile = ""
)

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$PluginRoot = Resolve-Path (Join-Path $ScriptDir "..\..")
$ProjectDir = Resolve-Path (Join-Path $PluginRoot "..\..")
$WorkspaceRoot = Resolve-Path (Join-Path $ProjectDir "..")

if ([string]::IsNullOrWhiteSpace($EngineRoot))
{
	$EngineRoot = Join-Path $WorkspaceRoot "Engine"
}
if ([string]::IsNullOrWhiteSpace($ProjectFile))
{
	$DetectedProject = Get-ChildItem -Path $ProjectDir -Filter "*.uproject" -File | Select-Object -First 1; $ProjectFile = if ($DetectedProject) { $DetectedProject.FullName } else { Join-Path $ProjectDir "TestProject.uproject" }
}
if ([string]::IsNullOrWhiteSpace($ExePath))
{
	$Suffix = if ($Configuration -eq "Development") { "" } else { "-Win64-$Configuration" }
	$ExePath = Join-Path $ProjectDir "Binaries\Win64\AngelscriptRuntimeJITTests\AngelscriptRuntimeJITTests$Suffix.exe"
}

if ($Build)
{
	$Dotnet = Get-ChildItem (Join-Path $EngineRoot "Engine\Binaries\ThirdParty\DotNet") -Recurse -Filter "dotnet.exe" |
		Where-Object { $_.FullName -like "*win-x64*" } |
		Select-Object -First 1 -ExpandProperty FullName
	if (-not $Dotnet)
	{
		throw "Could not find win-x64 dotnet.exe under $EngineRoot"
	}
	$Ubt = Join-Path $EngineRoot "Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll"
	Write-Host "[RunRuntimeJITTests] Building AngelscriptRuntimeJITTests ($Configuration)..."
	& $Dotnet $Ubt AngelscriptRuntimeJITTests Win64 $Configuration "-Project=$ProjectFile" -Mode=Test -NoMutex -NoUBA -Progress
	if ($LASTEXITCODE -ne 0)
	{
		exit $LASTEXITCODE
	}
}

if (-not (Test-Path $ExePath))
{
	throw "AngelscriptRuntimeJITTests executable not found: $ExePath (pass -Build to compile it)"
}

$env:UE_ENGINE_ROOT = $EngineRoot
$ArgsList = @()
if (-not [string]::IsNullOrWhiteSpace($Filter))
{
	$ArgsList += $Filter
}
Write-Host "[RunRuntimeJITTests] Running $ExePath $($ArgsList -join ' ')"
& $ExePath @ArgsList
exit $LASTEXITCODE
