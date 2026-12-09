[CmdletBinding()]
param(
	[string]$Configuration = "Development",
	[string]$Scale = "",
	[string]$CaseFilter = "",
	[string]$Config = "",
	[string]$ReportDir = "",
	[double]$MaxVmDriftPct = 15.0,
	[switch]$SkipStaticJIT,
	[switch]$SkipCompilePerf,
	[switch]$Build,
	[string]$EngineRoot = "",
	[string]$ProjectFile = ""
)

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$PluginRoot = Resolve-Path (Join-Path $ScriptDir "..\..")
$ProjectDir = Resolve-Path (Join-Path $PluginRoot "..\..")
$WorkspaceRoot = Resolve-Path (Join-Path $ProjectDir "..")

if ([string]::IsNullOrWhiteSpace($ReportDir))
{
	$Timestamp = Get-Date -Format "yyyyMMdd-HHmmss"
	$RunId = [Guid]::NewGuid().ToString("N").Substring(0, 8)
	$ReportDir = Join-Path $WorkspaceRoot "Saved\AgentTemp\perf-runs\run-$Timestamp-$RunId"
}
New-Item -ItemType Directory -Force -Path $ReportDir | Out-Null
$ReportDir = (Resolve-Path $ReportDir).Path

Write-Host "[RunFullPerfSuite] Configuration=$Configuration Scale='$Scale' CaseFilter='$CaseFilter' ReportDir=$ReportDir"

# 1. RuntimeJIT + C++ + VM benchmarks (+ optional CompilePerf)
$PerfScript = Join-Path $ScriptDir "RunPerfTests.ps1"
$PerfArgs = @{
	Configuration = $Configuration
	ReportDir     = $ReportDir
	NoLatestSync  = $true
}
if ($Build) { $PerfArgs["Build"] = $true }
if (-not [string]::IsNullOrWhiteSpace($Scale)) { $PerfArgs["Scale"] = $Scale }
if (-not [string]::IsNullOrWhiteSpace($CaseFilter)) { $PerfArgs["CaseFilter"] = $CaseFilter }
if (-not [string]::IsNullOrWhiteSpace($Config)) { $PerfArgs["Config"] = $Config }
if (-not [string]::IsNullOrWhiteSpace($EngineRoot)) { $PerfArgs["EngineRoot"] = $EngineRoot }
if (-not [string]::IsNullOrWhiteSpace($ProjectFile)) { $PerfArgs["ProjectFile"] = $ProjectFile }
if ($SkipCompilePerf) { $PerfArgs["Filter"] = "[Benchmark]" }

& $PerfScript @PerfArgs
if ($LASTEXITCODE -ne 0)
{
	throw "RunPerfTests.ps1 failed with exit code $LASTEXITCODE"
}

# 2. StaticJIT benchmarks (BytecodeJIT + TypedASTJIT) with identical config/scale
if (-not $SkipStaticJIT)
{
	$JitScript = Join-Path $ScriptDir "RunJITTests.ps1"
	$JitArgs = @{
		Stage         = "All"
		PerfOnly      = $true
		GenFilter     = "AngelscriptJITGen.StaticJIT.GenerateDualBackendsAndWriteHandoffManifest"
		Filter        = "[JITPerf]"
		Configuration = $Configuration
		ReportDir     = $ReportDir
	}
	if ($Build) { $JitArgs["Build"] = $true }
	if (-not [string]::IsNullOrWhiteSpace($Scale)) { $JitArgs["Scale"] = $Scale }
	if (-not [string]::IsNullOrWhiteSpace($CaseFilter)) { $JitArgs["CaseFilter"] = $CaseFilter }
	if (-not [string]::IsNullOrWhiteSpace($Config)) { $JitArgs["PerfConfig"] = $Config }
	if (-not [string]::IsNullOrWhiteSpace($EngineRoot)) { $JitArgs["EngineRoot"] = $EngineRoot }
	if (-not [string]::IsNullOrWhiteSpace($ProjectFile)) { $JitArgs["ProjectFile"] = $ProjectFile }

	& $JitScript @JitArgs
	if ($LASTEXITCODE -ne 0)
	{
		throw "RunJITTests.ps1 failed with exit code $LASTEXITCODE"
	}
}

# 3. Fail-Closed aggregation into UnifiedPerfReport.json + UnifiedPerfReport.md
$Aggregator = Join-Path $ScriptDir "PerfReportAggregator.py"
& python $Aggregator --report-dir $ReportDir --max-vm-drift-pct $MaxVmDriftPct
if ($LASTEXITCODE -ne 0)
{
	throw "PerfReportAggregator.py failed with exit code $LASTEXITCODE"
}

# 4. Sync latest snapshot
$LatestDir = Join-Path $WorkspaceRoot "Saved\AgentTemp\perf-runs\latest"
New-Item -ItemType Directory -Force -Path $LatestDir | Out-Null
Get-ChildItem -Path $ReportDir -File | ForEach-Object {
	Copy-Item -Path $_.FullName -Destination (Join-Path $LatestDir $_.Name) -Force
}

Write-Host "[RunFullPerfSuite] Completed! Unified report:"
Write-Host "  JSON: $(Join-Path $ReportDir 'UnifiedPerfReport.json')"
Write-Host "  MD:   $(Join-Path $ReportDir 'UnifiedPerfReport.md')"
Write-Host "  Latest synced to: $LatestDir"
exit 0
