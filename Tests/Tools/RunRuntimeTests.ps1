[CmdletBinding()]
param(
	[string]$Filter = "",
	[ValidateRange(1, 64)]
	[int]$Jobs = 8,
	[switch]$Build,
	[string]$Configuration = "Development",
	[string]$ExePath = "",
	[string]$EngineRoot = "",
	[string]$ProjectFile = "",
	[string]$ReportOut = "",
	[switch]$KeepScratch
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
	$ExePath = Join-Path $ProjectDir "Binaries\Win64\AngelscriptRuntimeTests\AngelscriptRuntimeTests$Suffix.exe"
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
	Write-Host "[RunRuntimeTests] Building AngelscriptRuntimeTests ($Configuration)..."
	& $Dotnet $Ubt AngelscriptRuntimeTests Win64 $Configuration "-Project=$ProjectFile" -Mode=Test -NoMutex -NoUBA -NoXGE -Progress
	if ($LASTEXITCODE -ne 0)
	{
		exit $LASTEXITCODE
	}
}

if (-not (Test-Path $ExePath))
{
	throw "AngelscriptRuntimeTests executable not found: $ExePath (pass -Build to compile it)"
}

# Discover matching test cases first so zero-match filters fail explicitly and shard count is bounded.
$ListArgs = @("--list-tests", "--verbosity", "quiet")
if (-not [string]::IsNullOrWhiteSpace($Filter))
{
	$ListArgs = @($Filter) + $ListArgs
}
$DiscoveredLines = & $ExePath @ListArgs 2>&1
if ($LASTEXITCODE -ne 0)
{
	Write-Error "Failed to list tests (exit $LASTEXITCODE): $($DiscoveredLines -join "`n")"
	exit $LASTEXITCODE
}
$MatchedTests = @($DiscoveredLines | ForEach-Object { $_.ToString().Trim() } | Where-Object { $_ -ne "" -and ([string]::IsNullOrWhiteSpace($Filter) -eq $false -or $_ -notlike "*.CodeMode.Runner") })
if ($MatchedTests.Count -eq 0)
{
	Write-Error "No test cases matched filter '$Filter'."
	exit 2
}

$ShardCount = [Math]::Min($Jobs, $MatchedTests.Count)
$RunId = [Guid]::NewGuid().ToString("N").Substring(0, 12)
$TempRoot = Join-Path $WorkspaceRoot "Saved\AgentTemp\bind-tests-migration\run-$RunId"
New-Item -ItemType Directory -Force -Path $TempRoot | Out-Null

$TotalSw = [System.Diagnostics.Stopwatch]::StartNew()
$Processes = @()

for ($ShardIndex = 0; $ShardIndex -lt $ShardCount; ++$ShardIndex)
{
	$ShardDir = Join-Path $TempRoot "shard-$ShardIndex"
	New-Item -ItemType Directory -Force -Path $ShardDir | Out-Null
	$XmlPath = Join-Path $ShardDir "junit.xml"
	$StdOutPath = Join-Path $ShardDir "stdout.log"
	$StdErrPath = Join-Path $ShardDir "stderr.log"

	$ProcArgs = @()
	if (-not [string]::IsNullOrWhiteSpace($Filter))
	{
		$ProcArgs += $Filter
	}
	$ProcArgs += "--order", "rand", "--rng-seed", "1", "--shard-count", "$ShardCount", "--shard-index", "$ShardIndex"
	$ProcArgs += "--reporter", "junit::out=$XmlPath"

	$Psi = New-Object System.Diagnostics.ProcessStartInfo
	$Psi.FileName = $ExePath
	foreach ($Arg in $ProcArgs)
	{
		[void]$Psi.ArgumentList.Add($Arg)
	}
	$Psi.WorkingDirectory = $ShardDir
	$Psi.UseShellExecute = $false
	$Psi.RedirectStandardOutput = $true
	$Psi.RedirectStandardError = $true
	$Psi.Environment["TEMP"] = $ShardDir
	$Psi.Environment["TMP"] = $ShardDir

	$Proc = New-Object System.Diagnostics.Process
	$Proc.StartInfo = $Psi
	[void]$Proc.Start()
	$OutTask = $Proc.StandardOutput.ReadToEndAsync()
	$ErrTask = $Proc.StandardError.ReadToEndAsync()

	$Processes += [PSCustomObject]@{
		ShardIndex = $ShardIndex
		Process = $Proc
		OutTask = $OutTask
		ErrTask = $ErrTask
		XmlPath = $XmlPath
		StdOutPath = $StdOutPath
		StdErrPath = $StdErrPath
	}
}

$AllCases = @()
$Failures = @()
$AnyFailed = $false

foreach ($Item in $Processes)
{
	$Item.Process.WaitForExit()
	$StdOut = $Item.OutTask.GetAwaiter().GetResult()
	$StdErr = $Item.ErrTask.GetAwaiter().GetResult()
	[System.IO.File]::WriteAllText($Item.StdOutPath, $StdOut)
	[System.IO.File]::WriteAllText($Item.StdErrPath, $StdErr)

	$ShardExit = $Item.Process.ExitCode
	$ShardHadFailure = $false

	if (Test-Path $Item.XmlPath)
	{
		try
		{
			[xml]$Doc = Get-Content $Item.XmlPath -Raw
		}
		catch
		{
			$AnyFailed = $true
			$Failures += [PSCustomObject]@{
				Shard = $Item.ShardIndex
				Name = "<shard-$($Item.ShardIndex)-xml-corrupt>"
				Message = "Shard exited with code $ShardExit and wrote incomplete JUnit XML. Tail: $(($StdOut -split "`n" | Select-Object -Last 6) -join ' | ')"
			}
			continue
		}
		$TestCases = @($Doc.SelectNodes("//testcase"))
		foreach ($Tc in $TestCases)
		{
			$Name = $Tc.name
			$FailureNodes = @($Tc.SelectNodes("failure"))
			$ErrorNodes = @($Tc.SelectNodes("error"))
			$Status = if ($FailureNodes.Count -gt 0 -or $ErrorNodes.Count -gt 0) { "failed" } else { "passed" }
			$Message = ""
			if ($Status -eq "failed")
			{
				$AnyFailed = $true
				$ShardHadFailure = $true
				$Details = @()
				foreach ($Node in ($FailureNodes + $ErrorNodes))
				{
					$Details += ($Node.message + " " + $Node.InnerText).Trim()
				}
				$Message = ($Details -join " | ")
				$Failures += [PSCustomObject]@{
					Shard = $Item.ShardIndex
					Name = $Name
					Message = $Message
				}
			}
			$AllCases += [PSCustomObject]@{
				name = $Name
				discovered = $true
				executed = $true
				status = $Status
				shard = $Item.ShardIndex
				timeSeconds = [double]$Tc.time
			}
		}
		if ($ShardExit -ne 0 -and -not (-not $ShardHadFailure -and $ShardExit -eq -1073740791))
		{
			$AnyFailed = $true
		}
	}
	elseif ($ShardExit -ne 0)
	{
		$AnyFailed = $true
		$Failures += [PSCustomObject]@{
			Shard = $Item.ShardIndex
			Name = "<shard-$($Item.ShardIndex)-crash>"
			Message = "Shard exited with code $ShardExit without JUnit report. StdErr: $StdErr"
		}
	}
}

$TotalSw.Stop()
$PassedCount = @($AllCases | Where-Object { $_.status -eq "passed" }).Count
$FailedCount = @($AllCases | Where-Object { $_.status -eq "failed" }).Count

$UniqueExecutedCount = @($AllCases | ForEach-Object { $_.name } | Select-Object -Unique).Count
if ($AllCases.Count -ne $MatchedTests.Count -or $UniqueExecutedCount -ne $MatchedTests.Count)
{
	$AnyFailed = $true
	$Failures += [PSCustomObject]@{
		Shard = -1
		Name = "<count-mismatch>"
		Message = "Expected $($MatchedTests.Count) unique discovered cases, observed $($AllCases.Count) executed ($UniqueExecutedCount unique)."
	}
}

$Report = [PSCustomObject]@{
	version = 1
	filter = $Filter
	shards = $ShardCount
	discovered = $MatchedTests.Count
	executed = $AllCases.Count
	passed = $PassedCount
	failed = $FailedCount
	durationMs = $TotalSw.ElapsedMilliseconds
	cases = $AllCases
}

if (-not [string]::IsNullOrWhiteSpace($ReportOut))
{
	$ReportDir = Split-Path -Parent $ReportOut
	if (-not [string]::IsNullOrWhiteSpace($ReportDir))
	{
		New-Item -ItemType Directory -Force -Path $ReportDir | Out-Null
	}
	$Report | ConvertTo-Json -Depth 6 | Set-Content -Path $ReportOut -Encoding UTF8
}

Write-Host "[RunRuntimeTests] Filter='$Filter' Shards=$ShardCount Discovered=$($MatchedTests.Count) Executed=$($AllCases.Count) Passed=$PassedCount Failed=$FailedCount WallClock=$($TotalSw.ElapsedMilliseconds) ms"

if ($Failures.Count -gt 0)
{
	foreach ($Fail in $Failures)
	{
		Write-Host "  [FAIL][shard $($Fail.Shard)] $($Fail.Name): $($Fail.Message)" -ForegroundColor Red
	}
}

if (-not $KeepScratch)
{
	$FallbackProgramDir = Join-Path $ProjectDir ("Engine\Programs\" + [System.IO.Path]::GetFileNameWithoutExtension($ProjectFile))
	if (Test-Path $FallbackProgramDir)
	{
		Remove-Item -Recurse -Force $FallbackProgramDir -ErrorAction SilentlyContinue
	}
	$FallbackEngineDir = Join-Path $ProjectDir "Engine"
	if ((Test-Path $FallbackEngineDir) -and @(Get-ChildItem -Path $FallbackEngineDir -Recurse -File -Force -ErrorAction SilentlyContinue).Count -eq 0)
	{
		Remove-Item -Recurse -Force $FallbackEngineDir -ErrorAction SilentlyContinue
	}
}

if ($AnyFailed)
{
	exit 1
}
exit 0
