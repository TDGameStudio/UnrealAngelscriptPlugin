[CmdletBinding()]
param(
	[string]$Filter = "Angelscript",
	[switch]$Build,
	[string]$Configuration = "Development",
	[string]$EngineRoot = "",
	[string]$ProjectFile = "",
	[string]$ReportOut = ""
)

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$PluginRoot = Resolve-Path (Join-Path $ScriptDir "..\..")
$ProjectDir = Resolve-Path (Join-Path $PluginRoot "..\..")
$WorkspaceRoot = Resolve-Path (Join-Path $ProjectDir "..")

if ([string]::IsNullOrWhiteSpace($ProjectFile))
{
	$DetectedProject = Get-ChildItem -Path $ProjectDir -Filter "*.uproject" -File | Select-Object -First 1; $ProjectFile = if ($DetectedProject) { $DetectedProject.FullName } else { Join-Path $ProjectDir "TestProject.uproject" }
}

function Resolve-EditorEngineRoot([string]$ExplicitRoot, [string]$UProjectPath)
{
	if (-not [string]::IsNullOrWhiteSpace($ExplicitRoot))
	{
		return $ExplicitRoot
	}
	if (-not [string]::IsNullOrWhiteSpace($env:UE_ENGINE_ROOT) -and (Test-Path $env:UE_ENGINE_ROOT))
	{
		return $env:UE_ENGINE_ROOT
	}

	# Prefer local workspace source engine tree before installed UE registry/Program Files.
	$SourceEngine = Join-Path $WorkspaceRoot "Engine"
	if (Test-Path (Join-Path $SourceEngine "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"))
	{
		return $SourceEngine
	}

	$Association = ""
	if (Test-Path $UProjectPath)
	{
		try
		{
			$ProjJson = Get-Content -Raw $UProjectPath | ConvertFrom-Json
			$Association = [string]$ProjJson.EngineAssociation
		}
		catch {}
	}

	if (-not [string]::IsNullOrWhiteSpace($Association))
	{
		if (Test-Path $Association)
		{
			return $Association
		}

		$LauncherDat = Join-Path $env:ProgramData "Epic\UnrealEngineLauncher\LauncherInstalled.dat"
		if (Test-Path $LauncherDat)
		{
			try
			{
				$Installed = Get-Content -Raw $LauncherDat | ConvertFrom-Json
				foreach ($Item in $Installed.InstallationList)
				{
					if ($Item.AppName -eq "UE_$Association" -and (Test-Path $Item.InstallLocation))
					{
						return [string]$Item.InstallLocation
					}
				}
			}
			catch {}
		}

		foreach ($Drive in @("C", "D", "E"))
		{
			$Candidate = "${Drive}:\Program Files\Epic Games\UE_$Association"
			if (Test-Path $Candidate)
			{
				return $Candidate
			}
		}
	}

	throw "Could not resolve Unreal Engine root for Editor tests (pass -EngineRoot or set UE_ENGINE_ROOT)."
}

$ResolvedEngineRoot = Resolve-EditorEngineRoot -ExplicitRoot $EngineRoot -UProjectPath $ProjectFile
$EditorCmd = Join-Path $ResolvedEngineRoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
if (-not (Test-Path $EditorCmd))
{
	throw "UnrealEditor-Cmd.exe not found: $EditorCmd"
}

if ($Build)
{
	$Dotnet = Get-ChildItem (Join-Path $ResolvedEngineRoot "Engine\Binaries\ThirdParty\DotNet") -Recurse -Filter "dotnet.exe" |
		Where-Object { $_.FullName -like "*win-x64*" } |
		Select-Object -First 1 -ExpandProperty FullName
	if (-not $Dotnet)
	{
		throw "Could not find win-x64 dotnet.exe under $ResolvedEngineRoot"
	}
	$Ubt = Join-Path $ResolvedEngineRoot "Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll"
	$TargetName = "$([System.IO.Path]::GetFileNameWithoutExtension($ProjectFile))Editor"
	Write-Host "[RunEditorTests] Building $TargetName ($Configuration)..."
	& $Dotnet $Ubt $TargetName Win64 $Configuration "-Project=$ProjectFile" -NoMutex -NoUBA -Progress
	if ($LASTEXITCODE -ne 0)
	{
		exit $LASTEXITCODE
	}
}

$RunId = [Guid]::NewGuid().ToString("N").Substring(0, 12)
$TempRoot = Join-Path $WorkspaceRoot "Saved\AgentTemp\editor-tests\run-$RunId"
$ReportDir = Join-Path $TempRoot "report"
$LogFile = Join-Path $TempRoot "editor.log"
New-Item -ItemType Directory -Force -Path $ReportDir | Out-Null

$ArgsList = @(
	"`"$ProjectFile`"",
	"`"-ExecCmds=Automation RunTests $Filter;Quit`"",
	"`"-TestExit=Automation Test Queue Empty`"",
	"`"-ReportExportPath=$ReportDir`"",
	"-NullRHI",
	"-NoSound",
	"-Unattended",
	"-NoSplash",
	"-NoP4",
	"-NoLiveCoding",
	"-NoAssetRegistryCacheWrite",
	"-NoStdoutLog",
	"`"-AbsLog=$LogFile`""
)

Write-Host "[RunEditorTests] Running '$Filter' via $EditorCmd ..."
$IndexJsonPath = Join-Path $ReportDir "index.json"
$Sw = [System.Diagnostics.Stopwatch]::StartNew()
$Proc = Start-Process -FilePath $EditorCmd -ArgumentList $ArgsList -PassThru -NoNewWindow

$TerminatedAfterReport = $false
$ReportStableSince = $null
$LastReportLength = -1L
$LastReportWriteUtc = [DateTime]::MinValue
$PostReportGraceSeconds = 15.0

while (-not $Proc.HasExited)
{
	Start-Sleep -Milliseconds 500
	$Proc.Refresh()
	if ($Proc.HasExited) { break }

	if (Test-Path $IndexJsonPath)
	{
		try
		{
			$Info = Get-Item -LiteralPath $IndexJsonPath -ErrorAction Stop
			if ($Info.Length -gt 0)
			{
				if ($Info.Length -ne $LastReportLength -or $Info.LastWriteTimeUtc -ne $LastReportWriteUtc)
				{
					$LastReportLength = $Info.Length
					$LastReportWriteUtc = $Info.LastWriteTimeUtc
					$ReportStableSince = $null
				}
				else
				{
					if ($null -eq $ReportStableSince)
					{
						# Verify the report JSON is complete and parseable before starting the grace timer.
						$null = Get-Content -Raw -Encoding UTF8 -LiteralPath $IndexJsonPath -ErrorAction Stop | ConvertFrom-Json -ErrorAction Stop
						$ReportStableSince = [DateTime]::UtcNow
					}
					elseif (([DateTime]::UtcNow - $ReportStableSince).TotalSeconds -ge $PostReportGraceSeconds)
					{
						Write-Warning ("[RunEditorTests] UnrealEditor-Cmd.exe (PID {0}) did not exit within {1}s after report/index.json stabilized; terminating hung shutdown process." -f $Proc.Id, [int]$PostReportGraceSeconds)
						Stop-Process -Id $Proc.Id -Force -ErrorAction SilentlyContinue
						$Proc.WaitForExit(5000) | Out-Null
						$TerminatedAfterReport = $true
						break
					}
				}
			}
		}
		catch
		{
			$ReportStableSince = $null
		}
	}
}
$Sw.Stop()

$EditorExitCode = if ($TerminatedAfterReport) { 0 } else { $Proc.ExitCode }

if (-not (Test-Path $IndexJsonPath))
{
	Write-Error "[RunEditorTests] Report index.json not generated (exit $EditorExitCode). See log: $LogFile"
	exit $(if ($EditorExitCode -ne 0) { $EditorExitCode } else { 1 })
}

$Raw = Get-Content -Raw -Encoding UTF8 $IndexJsonPath | ConvertFrom-Json
$Tests = @($Raw.tests)
$TotalCount = $Tests.Count
$PassedCount = 0
$FailedCount = 0
$SkippedCount = 0
$NotRunCount = 0
$Failures = New-Object System.Collections.Generic.List[object]

foreach ($T in $Tests)
{
	$State = [string]$T.state
	$ErrorEntries = @($T.entries | Where-Object { $_.event -and $_.event.type -eq "Error" })
	if ($State -eq "Success" -and $ErrorEntries.Count -eq 0)
	{
		$PassedCount++
	}
	elseif ($State -eq "Skipped")
	{
		$SkippedCount++
	}
	elseif ($State -eq "NotRun" -or $State -eq "InProcess")
	{
		$NotRunCount++
		$Failures.Add([PSCustomObject]@{
			name = [string]$T.fullTestPath
			state = $State
			errors = @("Test did not complete ($State)")
		})
	}
	else
	{
		$FailedCount++
		$ErrMsgs = @($ErrorEntries | ForEach-Object { [string]$_.event.message })
		if ($ErrMsgs.Count -eq 0) { $ErrMsgs = @("State=$State") }
		$Failures.Add([PSCustomObject]@{
			name = [string]$T.fullTestPath
			state = $State
			errors = $ErrMsgs
		})
	}
}

$Summary = [PSCustomObject]@{
	tier = "Editor"
	filter = $Filter
	engine_root = $ResolvedEngineRoot
	editor_exit_code = $EditorExitCode
	terminated_after_report = $TerminatedAfterReport
	total = $TotalCount
	passed = $PassedCount
	failed = $FailedCount
	skipped = $SkippedCount
	not_run = $NotRunCount
	duration_seconds = [Math]::Round($Sw.Elapsed.TotalSeconds, 3)
	log_path = $LogFile
	report_index = $IndexJsonPath
	failures = $Failures
}

if (-not [string]::IsNullOrWhiteSpace($ReportOut))
{
	$OutDir = Split-Path -Parent $ReportOut
	if (-not [string]::IsNullOrWhiteSpace($OutDir))
	{
		New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
	}
	$Summary | ConvertTo-Json -Depth 6 | Set-Content -Path $ReportOut -Encoding UTF8
}

Write-Host ("[RunEditorTests] {0}/{1} passed, {2} failed, {3} skipped, {4} not_run in {5}s (exit {6})" -f `
	$PassedCount, $TotalCount, $FailedCount, $SkippedCount, $NotRunCount, $Summary.duration_seconds, $EditorExitCode)

if ($TotalCount -eq 0)
{
	Write-Error "[RunEditorTests] Zero tests matched filter '$Filter'."
	exit 2
}
if ($FailedCount -gt 0 -or $NotRunCount -gt 0 -or $EditorExitCode -ne 0)
{
	foreach ($F in $Failures)
	{
		Write-Host ("  FAIL: {0} ({1}) -> {2}" -f $F.name, $F.state, ($F.errors -join " | ")) -ForegroundColor Red
	}
	exit 1
}
exit 0
