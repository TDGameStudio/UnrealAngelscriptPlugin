[CmdletBinding()]
param(
	[string]$Filter = "",
	[string]$CaseFilter = "",
	[string]$Config = "",
	[string]$Scale = "",
	[string]$ReportDir = "",
	[switch]$NoLatestSync,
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
	$ExePath = Join-Path $ProjectDir "Binaries\Win64\AngelscriptPerfTests\AngelscriptPerfTests$Suffix.exe"
}

if ([string]::IsNullOrWhiteSpace($ReportDir))
{
	$Timestamp = Get-Date -Format "yyyyMMdd-HHmmss"
	$RunId = [Guid]::NewGuid().ToString("N").Substring(0, 8)
	$ReportDir = Join-Path $WorkspaceRoot "Saved\AgentTemp\perf-runs\run-$Timestamp-$RunId"
}
New-Item -ItemType Directory -Force -Path $ReportDir | Out-Null
$ReportDir = (Resolve-Path $ReportDir).Path

$GitSha = "unknown"
try
{
	$ResolvedSha = (& git -C $PluginRoot rev-parse --short=12 HEAD 2>$null)
	if ($LASTEXITCODE -eq 0 -and -not [string]::IsNullOrWhiteSpace($ResolvedSha))
	{
		$GitSha = $ResolvedSha.Trim()
	}
}
catch
{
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
	Write-Host "[RunPerfTests] Building AngelscriptPerfTests ($Configuration)..."
	& $Dotnet $Ubt AngelscriptPerfTests Win64 $Configuration "-Project=$ProjectFile" -Mode=Test -NoMutex -NoUBA -NoXGE -Progress
	if ($LASTEXITCODE -ne 0)
	{
		exit $LASTEXITCODE
	}
}

if (-not (Test-Path $ExePath))
{
	throw "AngelscriptPerfTests executable not found: $ExePath (pass -Build to compile it)"
}

$env:UE_ENGINE_ROOT = $EngineRoot
$env:AS_PERF_REPORT_DIR = $ReportDir
$env:AS_PERF_CONFIGURATION = $Configuration
$env:AS_PERF_GIT_SHA = $GitSha
if (-not [string]::IsNullOrWhiteSpace($Config)) { $env:AS_PERF_CONFIG = $Config }
if (-not [string]::IsNullOrWhiteSpace($CaseFilter)) { $env:AS_PERF_FILTER = $CaseFilter }
if (-not [string]::IsNullOrWhiteSpace($Scale)) { $env:AS_PERF_SCALE = $Scale }
$ArgsList = @()
if (-not [string]::IsNullOrWhiteSpace($Filter))
{
	$ArgsList += $Filter
}
Write-Host "[RunPerfTests] Running $ExePath $($ArgsList -join ' ')"
Write-Host "[RunPerfTests] ReportDir=$ReportDir Config=$Configuration GitSha=$GitSha"
& $ExePath @ArgsList
$ExitCode = $LASTEXITCODE

if ($ExitCode -eq 0 -and -not $NoLatestSync)
{
	$LatestDir = Join-Path $WorkspaceRoot "Saved\AgentTemp\perf-runs\latest"
	New-Item -ItemType Directory -Force -Path $LatestDir | Out-Null
	Get-ChildItem -Path $ReportDir -File -ErrorAction SilentlyContinue | ForEach-Object {
		Copy-Item -Path $_.FullName -Destination (Join-Path $LatestDir $_.Name) -Force
	}
	Write-Host "[RunPerfTests] Reports archived to $ReportDir (synced to $LatestDir)"
}

exit $ExitCode
