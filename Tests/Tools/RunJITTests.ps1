[CmdletBinding()]
param(
	[ValidateSet("All", "Gen", "Run")]
	[string]$Stage = "All",
	[string]$Filter = "",
	[string]$GenFilter = "",
	[string]$ReportDir = "",
	[string]$Scale = "",
	[string]$CaseFilter = "",
	[string]$PerfConfig = "",
	[switch]$CuratedOnly,
	[switch]$PerfOnly,
	[switch]$Build,
	[ValidateSet("Default", "Full")]
	[string]$CorpusProfile = "Default",
	[string]$Configuration = "Development",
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

$Suffix = if ($Configuration -eq "Development") { "" } else { "-Win64-$Configuration" }
$GenExe = Join-Path $ProjectDir "Binaries\Win64\AngelscriptJITGenTests\AngelscriptJITGenTests$Suffix.exe"
$RunExe = Join-Path $ProjectDir "Binaries\Win64\AngelscriptJITRunTests\AngelscriptJITRunTests$Suffix.exe"
$ManifestPath = Join-Path $PluginRoot "Tests\AngelscriptJITRunTests\Generated\JITTestHandoffManifest.json"
$GeneratedDir = Split-Path -Parent $ManifestPath
$env:ANGELSCRIPT_JIT_CORPUS_PROFILE = $CorpusProfile
if ($CuratedOnly) { $env:ANGELSCRIPT_JIT_CURATED_ONLY = "1" } else { Remove-Item Env:ANGELSCRIPT_JIT_CURATED_ONLY -ErrorAction SilentlyContinue }
if ($PerfOnly) { $env:ANGELSCRIPT_JIT_PERF_ONLY = "1" } else { Remove-Item Env:ANGELSCRIPT_JIT_PERF_ONLY -ErrorAction SilentlyContinue }

function Invoke-UbtBuild([string]$TargetName)
{
	$Dotnet = Get-ChildItem (Join-Path $EngineRoot "Engine\Binaries\ThirdParty\DotNet") -Recurse -Filter "dotnet.exe" |
		Where-Object { $_.FullName -like "*win-x64*" } |
		Select-Object -First 1 -ExpandProperty FullName
	if (-not $Dotnet)
	{
		throw "Could not find win-x64 dotnet.exe under $EngineRoot"
	}
	$Ubt = Join-Path $EngineRoot "Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll"
	Write-Host "[RunJITTests] Building $TargetName ($Configuration)..."
	& $Dotnet $Ubt $TargetName Win64 $Configuration "-Project=$ProjectFile" -Mode=Test -Progress -NoMutex -NoUBA
	if ($LASTEXITCODE -ne 0)
	{
		throw "UBT build failed for $TargetName (exit $LASTEXITCODE)"
	}
}

$RunId = [Guid]::NewGuid().ToString("N").Substring(0, 12)
$SummaryDir = Join-Path $WorkspaceRoot "Saved\AgentTemp\jit-tests\run-$RunId"
New-Item -ItemType Directory -Force -Path $SummaryDir | Out-Null

$Summary = [ordered]@{
	runId = $RunId
	stage = $Stage
	configuration = $Configuration
	genPassed = $null
	genElapsedMs = 0
	runBuildSkipped = $false
	runBuildElapsedMs = 0
	runPassed = $null
	runElapsedMs = 0
	manifest = $null
}

# ── Stage 1: AngelscriptJITGenTests ──
if ($Stage -eq "All" -or $Stage -eq "Gen")
{
	if ($Build -or -not (Test-Path $GenExe))
	{
		Invoke-UbtBuild "AngelscriptJITGenTests"
	}
	Write-Host "[RunJITTests] Running AngelscriptJITGenTests..."
	$SwGen = [System.Diagnostics.Stopwatch]::StartNew()
	$GenArgs = @("--reporter", "console")
	if (-not [string]::IsNullOrWhiteSpace($GenFilter))
	{
		$GenArgs = @($GenFilter) + $GenArgs
	}
	elseif ($Stage -eq "Gen" -and -not [string]::IsNullOrWhiteSpace($Filter))
	{
		$GenArgs = @($Filter) + $GenArgs
	}
	& $GenExe @GenArgs
	$GenExit = $LASTEXITCODE
	$SwGen.Stop()
	$Summary.genElapsedMs = [int]$SwGen.ElapsedMilliseconds
	$Summary.genPassed = ($GenExit -eq 0)
	if ($GenExit -ne 0)
	{
		$Summary | ConvertTo-Json -Depth 6 | Set-Content -Path (Join-Path $SummaryDir "summary.json") -Encoding UTF8
		Write-Error "[RunJITTests] AngelscriptJITGenTests FAILED (exit $GenExit). Aborting before Run stage."
		exit $GenExit
	}
}

# ── Stage 2: Handoff Manifest Check + Conditional Incremental Build + AngelscriptJITRunTests ──
if ($Stage -eq "All" -or $Stage -eq "Run")
{
	if (-not (Test-Path $ManifestPath))
	{
		throw "[RunJITTests] Missing handoff manifest: $ManifestPath (run -Stage Gen first)"
	}
	$Manifest = Get-Content -Raw -Path $ManifestPath | ConvertFrom-Json
	$Summary.manifest = $Manifest

	$NeedsRunBuild = $Build -or (-not (Test-Path $RunExe)) -or ($Manifest.bAnyFileChanged -eq $true)
	if ($NeedsRunBuild)
	{
		$SwBuild = [System.Diagnostics.Stopwatch]::StartNew()
		Invoke-UbtBuild "AngelscriptJITRunTests"
		$SwBuild.Stop()
		$Summary.runBuildElapsedMs = [int]$SwBuild.ElapsedMilliseconds
		$Summary.runBuildSkipped = $false
	}
	else
	{
		Write-Host "[RunJITTests] Zero generated file changes detected (bAnyFileChanged=false) -> Skipping AngelscriptJITRunTests rebuild (0 ms)!"
		$Summary.runBuildSkipped = $true
	}

	Write-Host "[RunJITTests] Running AngelscriptJITRunTests..."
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
	$env:AS_PERF_CONFIGURATION = $Configuration
	$env:AS_PERF_GIT_SHA = $GitSha
	if (-not [string]::IsNullOrWhiteSpace($ReportDir))
	{
		New-Item -ItemType Directory -Force -Path $ReportDir | Out-Null
		$env:AS_PERF_REPORT_DIR = (Resolve-Path $ReportDir).Path
	}
	if (-not [string]::IsNullOrWhiteSpace($Scale)) { $env:AS_PERF_SCALE = $Scale }
	if (-not [string]::IsNullOrWhiteSpace($CaseFilter)) { $env:AS_PERF_FILTER = $CaseFilter }
	if (-not [string]::IsNullOrWhiteSpace($PerfConfig)) { $env:AS_PERF_CONFIG = $PerfConfig }
	$SwRun = [System.Diagnostics.Stopwatch]::StartNew()
	$RunArgs = @("--reporter", "console")
	if (-not [string]::IsNullOrWhiteSpace($Filter))
	{
		$RunArgs = @($Filter) + $RunArgs
	}
	& $RunExe @RunArgs
	$RunExit = $LASTEXITCODE
	$SwRun.Stop()
	$Summary.runElapsedMs = [int]$SwRun.ElapsedMilliseconds
	$Summary.runPassed = ($RunExit -eq 0)

	$CoveragePath = Join-Path $GeneratedDir "JITCoverageReport.json"
	if (Test-Path $CoveragePath)
	{
		$Cov = Get-Content $CoveragePath -Raw | ConvertFrom-Json
		$Summary["coverage"] = [ordered]@{
			moduleCount                 = $Cov.moduleCount
			totalFunctions              = $Cov.totalFunctions
			autoDiffFunctionCount       = $Cov.autoDiffFunctionCount
			typedASTHitFunctions        = $Cov.typedASTHitFunctions
			typedASTHitPercent          = [Math]::Round([double]$Cov.typedASTHitPercent, 1)
			nativeDirectCallCount       = $Cov.nativeDirectCallCount
			scriptCallNativeBridgeCount = $Cov.scriptCallNativeBridgeCount
			nativeDirectPercent         = [Math]::Round([double]$Cov.nativeDirectPercent, 1)
			coveredOpcodeCount          = $Cov.coveredOpcodeCount
			totalOpcodeCount            = $Cov.totalOpcodeCount
			opcodeCoveragePercent       = [Math]::Round([double]$Cov.opcodeCoveragePercent, 1)
			totalBytecodeInstructions   = $Cov.totalBytecodeInstructions
		}
		Write-Host ("[RunJITTests] Coverage: {0} modules, {1} functions, {2}/{3} opcodes ({4}%), TypedAST {5}/{6} ({7}%), NativeDirect {8}/{9} ({10}%)" -f `
			$Cov.moduleCount, $Cov.totalFunctions, $Cov.coveredOpcodeCount, $Cov.totalOpcodeCount, [Math]::Round([double]$Cov.opcodeCoveragePercent, 1), `
			$Cov.typedASTHitFunctions, $Cov.totalFunctions, [Math]::Round([double]$Cov.typedASTHitPercent, 1), `
			$Cov.nativeDirectCallCount, ($Cov.nativeDirectCallCount + $Cov.scriptCallNativeBridgeCount), [Math]::Round([double]$Cov.nativeDirectPercent, 1))
	}

	$PerfPath = Join-Path $GeneratedDir "JITPerfReport.json"
	if (Test-Path $PerfPath)
	{
		$Perf = Get-Content $PerfPath -Raw | ConvertFrom-Json
		$Summary["performance"] = $Perf
		Write-Host "[RunJITTests] Performance (median ms):"
		Write-Host ("  {0,-16} {1,10} {2,12} {3,12} {4,10} {5,10}" -f "Benchmark", "VM (ms)", "BC-JIT (ms)", "AST-JIT (ms)", "BC/VM", "AST/VM")
		foreach ($B in $Perf.benchmarks)
		{
			Write-Host ("  {0,-16} {1,10:F3} {2,12:F3} {3,12:F3} {4,9:F2}x {5,9:F2}x" -f `
				$B.name, [double]$B.vmMedianMs, [double]$B.bytecodeJitMedianMs, [double]$B.typedAstJitMedianMs, `
				[double]$B.bytecodeSpeedupVsVM, [double]$B.typedAstSpeedupVsVM)
		}
	}

	$SummaryPath = Join-Path $SummaryDir "summary.json"
	$Summary | ConvertTo-Json -Depth 6 | Set-Content -Path $SummaryPath -Encoding UTF8
	Write-Host "[RunJITTests] Summary written to: $SummaryPath"
	if ($RunExit -ne 0)
	{
		Write-Error "[RunJITTests] AngelscriptJITRunTests FAILED (exit $RunExit)."
		exit $RunExit
	}
}
else
{
	$CoveragePath = Join-Path $GeneratedDir "JITCoverageReport.json"
	if (Test-Path $CoveragePath)
	{
		$Cov = Get-Content $CoveragePath -Raw | ConvertFrom-Json
		$Summary["coverage"] = [ordered]@{
			moduleCount                 = $Cov.moduleCount
			totalFunctions              = $Cov.totalFunctions
			autoDiffFunctionCount       = $Cov.autoDiffFunctionCount
			typedASTHitFunctions        = $Cov.typedASTHitFunctions
			typedASTHitPercent          = [Math]::Round([double]$Cov.typedASTHitPercent, 1)
			nativeDirectCallCount       = $Cov.nativeDirectCallCount
			scriptCallNativeBridgeCount = $Cov.scriptCallNativeBridgeCount
			nativeDirectPercent         = [Math]::Round([double]$Cov.nativeDirectPercent, 1)
			coveredOpcodeCount          = $Cov.coveredOpcodeCount
			totalOpcodeCount            = $Cov.totalOpcodeCount
			opcodeCoveragePercent       = [Math]::Round([double]$Cov.opcodeCoveragePercent, 1)
			totalBytecodeInstructions   = $Cov.totalBytecodeInstructions
		}
		Write-Host ("[RunJITTests] Coverage: {0} modules, {1} functions, {2}/{3} opcodes ({4}%), TypedAST {5}/{6} ({7}%), NativeDirect {8}/{9} ({10}%)" -f `
			$Cov.moduleCount, $Cov.totalFunctions, $Cov.coveredOpcodeCount, $Cov.totalOpcodeCount, [Math]::Round([double]$Cov.opcodeCoveragePercent, 1), `
			$Cov.typedASTHitFunctions, $Cov.totalFunctions, [Math]::Round([double]$Cov.typedASTHitPercent, 1), `
			$Cov.nativeDirectCallCount, ($Cov.nativeDirectCallCount + $Cov.scriptCallNativeBridgeCount), [Math]::Round([double]$Cov.nativeDirectPercent, 1))
	}

	$PerfPath = Join-Path $GeneratedDir "JITPerfReport.json"
	if (Test-Path $PerfPath)
	{
		$Perf = Get-Content $PerfPath -Raw | ConvertFrom-Json
		$Summary["performance"] = $Perf
		Write-Host "[RunJITTests] Performance (median ms):"
		Write-Host ("  {0,-16} {1,10} {2,12} {3,12} {4,10} {5,10}" -f "Benchmark", "VM (ms)", "BC-JIT (ms)", "AST-JIT (ms)", "BC/VM", "AST/VM")
		foreach ($B in $Perf.benchmarks)
		{
			Write-Host ("  {0,-16} {1,10:F3} {2,12:F3} {3,12:F3} {4,9:F2}x {5,9:F2}x" -f `
				$B.name, [double]$B.vmMedianMs, [double]$B.bytecodeJitMedianMs, [double]$B.typedAstJitMedianMs, `
				[double]$B.bytecodeSpeedupVsVM, [double]$B.typedAstSpeedupVsVM)
		}
	}

	$SummaryPath = Join-Path $SummaryDir "summary.json"
	$Summary | ConvertTo-Json -Depth 6 | Set-Content -Path $SummaryPath -Encoding UTF8
	Write-Host "[RunJITTests] Summary written to: $SummaryPath"
}

Write-Host "[RunJITTests] ALL PASSED."
exit 0
