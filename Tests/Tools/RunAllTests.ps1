[CmdletBinding()]
param(
	[string[]]$Tiers = @("Core", "Bind", "Game", "Editor"),
	[ValidateRange(1, 64)]
	[int]$Jobs = 16,
	[switch]$Build,
	[string]$Configuration = "Development",
	[string]$EditorFilter = "Angelscript",
	[string]$ReportDir = ""
)

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$PluginRoot = Resolve-Path (Join-Path $ScriptDir "..\..")
$ProjectDir = Resolve-Path (Join-Path $PluginRoot "..\..")
$WorkspaceRoot = Resolve-Path (Join-Path $ProjectDir "..")

if ([string]::IsNullOrWhiteSpace($ReportDir))
{
	$RunId = [Guid]::NewGuid().ToString("N").Substring(0, 12)
	$ReportDir = Join-Path $WorkspaceRoot "Saved\AgentTemp\all-tests\run-$RunId"
}
New-Item -ItemType Directory -Force -Path $ReportDir | Out-Null

# Support comma-separated single string as well as string array
$SelectedTiers = @()
foreach ($Item in $Tiers)
{
	foreach ($Part in ($Item -split ","))
	{
		$Trimmed = $Part.Trim()
		if ($Trimmed -ne "") { $SelectedTiers += $Trimmed }
	}
}

$Results = New-Object System.Collections.Generic.List[object]
$OverallSw = [System.Diagnostics.Stopwatch]::StartNew()
$AnyFailed = $false
$BindBuilt = $false

foreach ($Tier in $SelectedTiers)
{
	$TierSw = [System.Diagnostics.Stopwatch]::StartNew()
	$ReportPath = Join-Path $ReportDir "$($Tier.ToLowerInvariant()).json"
	$ExitCode = 0

	switch -Exact ($Tier.ToLowerInvariant())
	{
		"core"
		{
			$CmdArgs = @{
				Jobs = $Jobs
				Configuration = $Configuration
				ReportOut = $ReportPath
			}
			if ($Build) { $CmdArgs["Build"] = $true }
			Write-Host "`n=== [Tier: Core] ===" -ForegroundColor Cyan
			& (Join-Path $ScriptDir "RunCoreTests.ps1") @CmdArgs
			$ExitCode = $LASTEXITCODE
		}
		"bind"
		{
			$CmdArgs = @{
				Filter = "~[Game]"
				Jobs = $Jobs
				Configuration = $Configuration
				ReportOut = $ReportPath
			}
			if ($Build -and -not $BindBuilt)
			{
				$CmdArgs["Build"] = $true
				$BindBuilt = $true
			}
			Write-Host "`n=== [Tier: Bind] ===" -ForegroundColor Cyan
			& (Join-Path $ScriptDir "RunBindTests.ps1") @CmdArgs
			$ExitCode = $LASTEXITCODE
		}
		"game"
		{
			$CmdArgs = @{
				Filter = "[Game]"
				Jobs = $Jobs
				Configuration = $Configuration
				ReportOut = $ReportPath
			}
			if ($Build -and -not $BindBuilt)
			{
				$CmdArgs["Build"] = $true
				$BindBuilt = $true
			}
			Write-Host "`n=== [Tier: Game] ===" -ForegroundColor Cyan
			& (Join-Path $ScriptDir "RunBindTests.ps1") @CmdArgs
			$ExitCode = $LASTEXITCODE
		}
		"editor"
		{
			$CmdArgs = @{
				Filter = $EditorFilter
				Configuration = $Configuration
				ReportOut = $ReportPath
			}
			if ($Build) { $CmdArgs["Build"] = $true }
			Write-Host "`n=== [Tier: Editor] ===" -ForegroundColor Cyan
			& (Join-Path $ScriptDir "RunEditorTests.ps1") @CmdArgs
			$ExitCode = $LASTEXITCODE
		}
		default
		{
			throw "Unknown tier '$Tier'. Supported tiers: Core, Bind, Game, Editor."
		}
	}

	$TierSw.Stop()
	$Passed = $null
	$Failed = $null
	$Total = $null
	if (Test-Path $ReportPath)
	{
		try
		{
			$Json = Get-Content -Raw $ReportPath | ConvertFrom-Json
			if ($null -ne $Json.passed) { $Passed = $Json.passed }
			if ($null -ne $Json.failed) { $Failed = $Json.failed }
			if ($null -ne $Json.total) { $Total = $Json.total }
			elseif ($null -ne $Json.discovered) { $Total = $Json.discovered }
		}
		catch {}
	}

	if ($ExitCode -ne 0) { $AnyFailed = $true }
	$Results.Add([PSCustomObject]@{
		tier = $Tier
		status = if ($ExitCode -eq 0) { "PASS" } else { "FAIL" }
		exit_code = $ExitCode
		passed = $Passed
		failed = $Failed
		total = $Total
		duration_seconds = [Math]::Round($TierSw.Elapsed.TotalSeconds, 2)
		report = $ReportPath
	})
}

$OverallSw.Stop()
$SummaryPath = Join-Path $ReportDir "summary.json"
$OverallSummary = [PSCustomObject]@{
	overall_status = if ($AnyFailed) { "FAIL" } else { "PASS" }
	total_duration_seconds = [Math]::Round($OverallSw.Elapsed.TotalSeconds, 2)
	tiers = $Results
}
$OverallSummary | ConvertTo-Json -Depth 5 | Set-Content -Path $SummaryPath -Encoding UTF8

Write-Host "`n================ 4-Tier Test Summary ================" -ForegroundColor Green
$Results | Format-Table tier, status, passed, failed, total, duration_seconds -AutoSize
Write-Host ("Total elapsed: {0}s | Summary: {1}" -f $OverallSummary.total_duration_seconds, $SummaryPath)

if ($AnyFailed) { exit 1 }
exit 0
