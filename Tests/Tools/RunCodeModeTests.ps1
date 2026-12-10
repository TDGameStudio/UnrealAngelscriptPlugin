#Requires -Version 7.0
[CmdletBinding()]
param(
	[int]$Iter = 0,
	[switch]$Baseline,
	[switch]$StrictSupportedNow,
	[switch]$FailedOnly,
	[switch]$ChangedOnly,
	[string]$Filter = "",
	[string]$Profile = "",
	[ValidateSet("All", "Shared", "Game", "Editor")]
	[string]$Tier = "All",
	[ValidateRange(1, 32)]
	[int]$EditorJobs = 4,
	[ValidateRange(1, 32)]
	[int]$BindJobs = 8,
	[ValidateRange(1, 32)]
	[int]$GameJobs = 8,
	[switch]$WithScreenshots,
	[switch]$NoReuseFixture,
	[switch]$SmokeCrashRecovery,
	[switch]$EnableSmokeCrashHooks,
	[string]$ReportOut = "",
	[string]$OutDir = "Saved/AgentTemp/codemode-context-and-harness",
	[string]$Configuration = "Development",
	[string]$EngineRoot = "",
	[string]$ProjectFile = "",
	[int]$StartupTimeoutSec = 150,
	[int]$FixtureTimeoutSec = 60,
	[int]$ScenarioTimeoutSec = 30
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

if ($SmokeCrashRecovery -and -not $EnableSmokeCrashHooks)
{
	throw "-SmokeCrashRecovery requires -EnableSmokeCrashHooks to explicitly opt into intentional crash/hang injection."
}

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$PluginRoot = (Resolve-Path (Join-Path $ScriptDir "..\..")).Path
$ProjectDir = (Resolve-Path (Join-Path $PluginRoot "..\..")).Path
$WorkspaceRoot = (Resolve-Path (Join-Path $ProjectDir "..")).Path

if ([string]::IsNullOrWhiteSpace($ProjectFile))
{
	$DetectedProject = Get-ChildItem -Path $ProjectDir -Filter "*.uproject" -File | Select-Object -First 1; $ProjectFile = if ($DetectedProject) { $DetectedProject.FullName } else { Join-Path $ProjectDir "TestProject.uproject" }
}

if (-not [System.IO.Path]::IsPathRooted($OutDir))
{
	$OutDir = Join-Path $WorkspaceRoot $OutDir
}

$CorpusRoot = Join-Path $PluginRoot "Tests\TestCode\Authored\CodeMode"
$HarnessScript = Join-Path $PluginRoot "Tests\CodeModeRuntime\Harness\RunCodeModeSuite.as"
$LibRoot = Join-Path $PluginRoot "Tests\CodeModeRuntime\Lib"

if (-not (Test-Path -LiteralPath $CorpusRoot))
{
	throw "Code Mode corpus directory not found: $CorpusRoot"
}
if (-not (Test-Path -LiteralPath $HarnessScript))
{
	throw "Code Mode harness script not found: $HarnessScript"
}

# Clamp EditorJobs when screenshots are enabled to avoid DX12 DEVICE_HUNG under heavy VRAM contention
if ($WithScreenshots -and $EditorJobs -gt 2)
{
	Write-Host "[RunCodeModeTests] Clamping -EditorJobs from $EditorJobs to 2 because -WithScreenshots is enabled."
	$EditorJobs = 2
}
$EffectiveFixtureTimeoutSec = if ($WithScreenshots) { [Math]::Max($FixtureTimeoutSec, 120) } else { $FixtureTimeoutSec }
$EffectiveScenarioTimeoutSec = if ($SmokeCrashRecovery) { [Math]::Min($ScenarioTimeoutSec, 5) } else { $ScenarioTimeoutSec }
$PostShardCompleteGraceSec = 15.0
$MaxConsecutiveFixtureCrashes = 3
$Catch2WindowsExitCode = -1073740791 # 0xC0000409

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

	throw "Could not resolve Unreal Engine root for Editor workers (pass -EngineRoot or set UE_ENGINE_ROOT)."
}

function Kill-ProcessTree([int]$ProcessId)
{
	if ($ProcessId -le 0) { return }
	try
	{
		& taskkill /PID $ProcessId /T /F 2>&1 | Out-Null
	}
	catch {}
	try
	{
		Stop-Process -Id $ProcessId -Force -ErrorAction SilentlyContinue
	}
	catch {}
}

function Get-ObjProp($Obj, [string]$Name, $DefaultValue = $null)
{
	if ($null -eq $Obj) { return $DefaultValue }
	$Prop = $Obj.PSObject.Properties[$Name]
	if ($null -eq $Prop) { return $DefaultValue }
	return $Prop.Value
}

$RxTopic = [regex]::new('@topic[ \t]+([^\r\n]+)', [System.Text.RegularExpressions.RegexOptions]::Compiled)
$RxMissingSymbol = [regex]::new("(?:No matching signatures to|Identifier|No symbol named|Unable to resolve|Type)\s+'([^']+)'", [System.Text.RegularExpressions.RegexOptions]::Compiled)

function Parse-CorpusFileMeta([string]$FullPath, [string]$RelPath)
{
	$Content = [System.IO.File]::ReadAllText($FullPath)
	$Status = "Unknown"
	$Fixture = ""
	$Access = "ReadOnly"
	$ExpectedOutcome = "ExecPassed"
	$IsNegative = $false
	$Caps = [System.Collections.Generic.List[string]]::new()

	foreach ($Match in $RxTopic.Matches($Content))
	{
		$RawTopicLine = $Match.Groups[1].Value.Trim()
		if ($RawTopicLine.EndsWith("*/")) { $RawTopicLine = $RawTopicLine.Substring(0, $RawTopicLine.Length - 2).Trim() }
		foreach ($Part in $RawTopicLine.Split(','))
		{
			$Token = $Part.Trim()
			if ($Token.Length -eq 0) { continue }
			if ($Token.StartsWith("Status:", [System.StringComparison]::OrdinalIgnoreCase))
			{
				$Status = $Token.Substring(7)
			}
			elseif ($Token.StartsWith("Fixture:", [System.StringComparison]::OrdinalIgnoreCase))
			{
				$Fixture = $Token.Substring(8)
			}
			elseif ($Token.StartsWith("Access:", [System.StringComparison]::OrdinalIgnoreCase))
			{
				$Access = $Token.Substring(7)
			}
			elseif ($Token.StartsWith("ExpectedOutcome:", [System.StringComparison]::OrdinalIgnoreCase))
			{
				$ExpectedOutcome = $Token.Substring(16)
			}
			elseif ($Token.Equals("CodeModeNegative", [System.StringComparison]::OrdinalIgnoreCase))
			{
				$IsNegative = $true
			}
			elseif ($Token.StartsWith("Cap:", [System.StringComparison]::OrdinalIgnoreCase))
			{
				$Caps.Add($Token.Substring(4))
			}
		}
	}

	$TierName = "Editor"
	if ($RelPath.StartsWith("Shared/", [System.StringComparison]::OrdinalIgnoreCase))
	{
		$TierName = "Shared"
	}
	elseif ($RelPath.StartsWith("Game/", [System.StringComparison]::OrdinalIgnoreCase))
	{
		$TierName = "Game"
	}
	elseif ($RelPath.StartsWith("Editor/", [System.StringComparison]::OrdinalIgnoreCase))
	{
		$TierName = "Editor"
	}

	$ResolvedProfile = $Fixture
	if ([string]::IsNullOrWhiteSpace($ResolvedProfile))
	{
		if ($TierName -eq "Shared")
		{
			$ResolvedProfile = "SharedOnly"
		}
		elseif ($TierName -eq "Game")
		{
			$ResolvedProfile = "RuntimeGameWorld"
		}
		else
		{
			$NeedsAssets = ($Content -match 'AssetRegistry|/Game/|UDataTable|UMaterialInstanceConstant|UBlueprint|UObjectRedirector')
			$NeedsScene = ($Content -match 'GetAllActorsOfClass|SpawnActor|GetSelectedActors|ULightComponent|UStaticMeshComponent')
			if ($NeedsAssets -and $NeedsScene) { $ResolvedProfile = "EditorHybrid" }
			elseif ($NeedsAssets) { $ResolvedProfile = "EditorAssetSandbox" }
			else { $ResolvedProfile = "EditorSceneLevel" }
		}
	}

	return [PSCustomObject]@{
		RelPath         = $RelPath
		FullPath        = $FullPath
		Tier            = $TierName
		Status          = $Status
		FixtureProfile  = $ResolvedProfile
		Access          = $Access
		ExpectedOutcome = $ExpectedOutcome
		IsNegative      = $IsNegative
		Caps            = @($Caps)
	}
}

function Extract-MissingSymbols($Diagnostics)
{
	$Symbols = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::Ordinal)
	if ($null -eq $Diagnostics) { return @() }
	foreach ($Diag in @($Diagnostics))
	{
		$Msg = [string](Get-ObjProp $Diag "message" "")
		if ([string]::IsNullOrWhiteSpace($Msg)) { continue }
		foreach ($M in $RxMissingSymbol.Matches($Msg))
		{
			$Sym = $M.Groups[1].Value.Trim()
			if (-not [string]::IsNullOrWhiteSpace($Sym))
			{
				[void]$Symbols.Add($Sym)
			}
		}
	}
	return @($Symbols | Sort-Object)
}

function Get-PreviousFailedFiles([string]$BaseOutDir, [int]$CurrentIter)
{
	$CandidatePaths = [System.Collections.Generic.List[string]]::new()
	if ($CurrentIter -gt 0)
	{
		$PrevPath = Join-Path $BaseOutDir ("iter{0}\failures_iter{0}.json" -f ($CurrentIter - 1))
		if (Test-Path -LiteralPath $PrevPath)
		{
			$CandidatePaths.Add($PrevPath)
		}
	}
	if ($CandidatePaths.Count -eq 0 -and (Test-Path -LiteralPath $BaseOutDir))
	{
		$Found = Get-ChildItem -Path $BaseOutDir -Recurse -Filter "failures_iter*.json" -ErrorAction SilentlyContinue |
			Sort-Object LastWriteTimeUtc -Descending |
			Select-Object -First 1
		if ($null -ne $Found)
		{
			$CandidatePaths.Add($Found.FullName)
		}
	}
	if ($CandidatePaths.Count -eq 0)
	{
		throw "-FailedOnly specified, but no previous failures_iter*.json was found under $BaseOutDir."
	}

	$Chosen = $CandidatePaths[0]
	Write-Host "[RunCodeModeTests] -FailedOnly reading previous failures from: $Chosen"
	$Raw = Get-Content -Raw -Encoding UTF8 -LiteralPath $Chosen | ConvertFrom-Json
	$Set = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)
	$Items = if ($Raw -is [System.Array]) { $Raw } else { @(Get-ObjProp $Raw "failures" @()) }
	foreach ($Item in @($Items))
	{
		$FileVal = [string](Get-ObjProp $Item "file" "")
		if (-not [string]::IsNullOrWhiteSpace($FileVal))
		{
			[void]$Set.Add($FileVal.Replace('\', '/'))
		}
	}
	return $Set
}

function Get-GitChangedCorpusFiles()
{
	$Set = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)
	$GitRoots = @($PluginRoot, $WorkspaceRoot)
	foreach ($Root in $GitRoots)
	{
		if (-not (Test-Path (Join-Path $Root ".git"))) { continue }
		try
		{
			$StatusLines = & git -C $Root status --porcelain 2>$null
			foreach ($Line in @($StatusLines))
			{
				if ([string]::IsNullOrWhiteSpace($Line) -or $Line.Length -lt 4) { continue }
				$Rel = $Line.Substring(3).Trim().Trim('"').Replace('\', '/')
				if ($Rel -match ' -> ') { $Rel = ($Rel -split ' -> ')[-1].Trim() }
				$Marker = "Tests/TestCode/Authored/CodeMode/"
				$Idx = $Rel.IndexOf($Marker, [System.StringComparison]::OrdinalIgnoreCase)
				if ($Idx -ge 0 -and $Rel.EndsWith(".as", [System.StringComparison]::OrdinalIgnoreCase))
				{
					[void]$Set.Add($Rel.Substring($Idx + $Marker.Length))
				}
			}
			$DiffLines = & git -C $Root diff --name-only HEAD 2>$null
			foreach ($Line in @($DiffLines))
			{
				$Rel = [string]$Line
				$Rel = $Rel.Trim().Replace('\', '/')
				$Marker = "Tests/TestCode/Authored/CodeMode/"
				$Idx = $Rel.IndexOf($Marker, [System.StringComparison]::OrdinalIgnoreCase)
				if ($Idx -ge 0 -and $Rel.EndsWith(".as", [System.StringComparison]::OrdinalIgnoreCase))
				{
					[void]$Set.Add($Rel.Substring($Idx + $Marker.Length))
				}
			}
		}
		catch {}
	}
	return $Set
}

# 1. Discover corpus files & separate the 12 top-level CatalogUnitFixtures
$AllDiskFiles = [System.IO.Directory]::EnumerateFiles($CorpusRoot, "*.as", [System.IO.SearchOption]::AllDirectories) |
	ForEach-Object {
		$Rel = [System.IO.Path]::GetRelativePath($CorpusRoot, $_).Replace('\', '/')
		[PSCustomObject]@{ FullPath = $_; RelPath = $Rel }
	} | Sort-Object RelPath

$CatalogUnitFixtures = [System.Collections.Generic.List[string]]::new()
$AllScenarios = [System.Collections.Generic.List[object]]::new()
$ScenarioMetaByPath = @{}

foreach ($Entry in $AllDiskFiles)
{
	if (-not $Entry.RelPath.Contains('/'))
	{
		$CatalogUnitFixtures.Add($Entry.RelPath)
		continue
	}
	$Meta = Parse-CorpusFileMeta -FullPath $Entry.FullPath -RelPath $Entry.RelPath
	$AllScenarios.Add($Meta)
	$ScenarioMetaByPath[$Meta.RelPath] = $Meta
}

# 2. Apply selection filters (-SmokeCrashRecovery / -FailedOnly / -ChangedOnly / -Tier / -Profile / -Filter)
$SelectedScenarios = [System.Collections.Generic.List[object]]::new()
$SmokeCrashFile = ""
$SmokeHangFile = ""

if ($SmokeCrashRecovery)
{
	$Candidates = @($AllScenarios | Where-Object {
		$_.Tier -eq "Shared" -and $_.Status -eq "SupportedNow" -and -not $_.IsNegative
	} | Select-Object -First 4)
	if ($Candidates.Count -lt 4)
	{
		throw "SmokeCrashRecovery requires at least 4 positive SupportedNow Shared scenarios; found $($Candidates.Count)."
	}
	foreach ($C in $Candidates) { $SelectedScenarios.Add($C) }
	$SmokeCrashFile = $Candidates[1].RelPath
	$SmokeHangFile = $Candidates[2].RelPath
	Write-Host "[RunCodeModeTests] SmokeCrashRecovery active: crash='$SmokeCrashFile', hang='$SmokeHangFile', total=$($SelectedScenarios.Count)"
}
else
{
	$FailedSet = if ($FailedOnly) { Get-PreviousFailedFiles -BaseOutDir $OutDir -CurrentIter $Iter } else { $null }
	$ChangedSet = if ($ChangedOnly) { Get-GitChangedCorpusFiles } else { $null }

	$IsSmokeProfile = (-not [string]::IsNullOrWhiteSpace($Profile)) -and $Profile.Equals("Smoke", [System.StringComparison]::OrdinalIgnoreCase)
	$SmokeCounts = @{}

	foreach ($S in $AllScenarios)
	{
		if ($Tier -ne "All" -and $S.Tier -ne $Tier) { continue }
		if ($IsSmokeProfile)
		{
			if ($S.Status -ne "SupportedNow") { continue }
		}
		elseif (-not [string]::IsNullOrWhiteSpace($Profile) -and -not $S.FixtureProfile.Equals($Profile, [System.StringComparison]::OrdinalIgnoreCase))
		{
			continue
		}
		if (-not [string]::IsNullOrWhiteSpace($Filter))
		{
			$Matched = ($S.RelPath -like $Filter) -or ($S.RelPath.IndexOf($Filter, [System.StringComparison]::OrdinalIgnoreCase) -ge 0)
			if (-not $Matched) { continue }
		}
		if ($null -ne $FailedSet -and -not $FailedSet.Contains($S.RelPath)) { continue }
		if ($null -ne $ChangedSet -and -not $ChangedSet.Contains($S.RelPath)) { continue }
		if ($IsSmokeProfile)
		{
			$BucketKey = "{0}|{1}|{2}" -f $S.Tier, $S.FixtureProfile, ($(if ($S.IsNegative) { "Neg" } else { "Pos" }))
			$Limit = if ($S.IsNegative) { 1 } else { 4 }
			$Cur = if ($SmokeCounts.ContainsKey($BucketKey)) { [int]$SmokeCounts[$BucketKey] } else { 0 }
			if ($Cur -ge $Limit) { continue }
			$SmokeCounts[$BucketKey] = $Cur + 1
		}
		$SelectedScenarios.Add($S)
	}
	if ($IsSmokeProfile)
	{
		Write-Host ("[RunCodeModeTests] Smoke profile active: selected {0} SupportedNow scenarios across {1} buckets." -f $SelectedScenarios.Count, $SmokeCounts.Count)
	}
}

# 3. Prepare iteration output directories
$IterDir = Join-Path $OutDir ("iter{0}" -f $Iter)
$CheckpointsDir = Join-Path $IterDir "checkpoints"
$ChecksDir = Join-Path $IterDir "checks"
$LogsDir = Join-Path $IterDir "logs"
$SnapshotsDir = Join-Path $IterDir "snapshots"
$ScreenshotsDir = Join-Path $IterDir "screenshots"
$TempWorkDir = Join-Path $IterDir "_tmp"

foreach ($Dir in @($IterDir, $CheckpointsDir, $ChecksDir, $LogsDir, $SnapshotsDir, $ScreenshotsDir, $TempWorkDir))
{
	New-Item -ItemType Directory -Force -Path $Dir | Out-Null
}

Write-Host ("[RunCodeModeTests] Iter={0} Selected={1} (CatalogUnitFixtures skipped={2}) Tier={3} Baseline={4} StrictSupportedNow={5}" -f `
	$Iter, $SelectedScenarios.Count, $CatalogUnitFixtures.Count, $Tier, $Baseline.IsPresent, $StrictSupportedNow.IsPresent)

if ($SelectedScenarios.Count -eq 0)
{
	Write-Warning "[RunCodeModeTests] Zero scenarios matched the current filters."
}

# Resolve required worker executables only for tiers that have selected scenarios
$Suffix = if ($Configuration -eq "Development") { "" } else { "-Win64-$Configuration" }
$BindTestsExe = Join-Path $ProjectDir "Binaries\Win64\AngelscriptRuntimeTests\AngelscriptRuntimeTests$Suffix.exe"
$GameTestsExe = Join-Path $ProjectDir "Binaries\Win64\AngelscriptGameTests\AngelscriptGameTests$Suffix.exe"
$EditorCmdExe = ""

$TierGroups = @{
	Shared = @($SelectedScenarios | Where-Object { $_.Tier -eq "Shared" })
	Game   = @($SelectedScenarios | Where-Object { $_.Tier -eq "Game" })
	Editor = @($SelectedScenarios | Where-Object { $_.Tier -eq "Editor" })
}

if ($TierGroups["Shared"].Count -gt 0 -and -not (Test-Path -LiteralPath $BindTestsExe))
{
	throw "AngelscriptRuntimeTests executable not found: $BindTestsExe"
}
if ($TierGroups["Game"].Count -gt 0 -and -not (Test-Path -LiteralPath $GameTestsExe))
{
	throw "AngelscriptGameTests executable not found: $GameTestsExe"
}
if ($TierGroups["Editor"].Count -gt 0)
{
	$ResolvedEngineRoot = Resolve-EditorEngineRoot -ExplicitRoot $EngineRoot -UProjectPath $ProjectFile
	$EditorCmdExe = Join-Path $ResolvedEngineRoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
	if (-not (Test-Path -LiteralPath $EditorCmdExe))
	{
		throw "UnrealEditor-Cmd.exe not found: $EditorCmdExe"
	}
}

# 4. Build shards per tier (sort by FixtureProfile/Access/RelPath and use contiguous chunking
#    to maximize ReadOnly fixture reuse; split Bind/Game shards if JSON would exceed 24KB env limit)
function Build-TierShards([string]$TierName, [array]$Scenarios, [int]$MaxJobs)
{
	$Shards = [System.Collections.Generic.List[object]]::new()
	if ($Scenarios.Count -eq 0) { return $Shards }

	$OrderedScenarios = if ($SmokeCrashRecovery)
	{
		@($Scenarios)
	}
	else
	{
		@($Scenarios | Sort-Object -Property FixtureProfile, Access, RelPath)
	}

	$NumShards = if ($SmokeCrashRecovery) { 1 } else { [Math]::Min($MaxJobs, $OrderedScenarios.Count) }
	$Buckets = @()
	if ($SmokeCrashRecovery -or $NumShards -le 1)
	{
		$Bucket = [System.Collections.Generic.List[string]]::new()
		foreach ($Sc in $OrderedScenarios) { $Bucket.Add($Sc.RelPath) }
		$Buckets += ,$Bucket
	}
	else
	{
		# Weighted LPT-balanced sharding:
		# Split scenarios into (FixtureProfile, Access, Status) micro-blocks (up to 16 ReadOnly per block,
		# or 1 per Mutate) and assign heaviest blocks to the lightest shard, then sort each shard's
		# scenarios by (FixtureProfile, Access, RelPath) so consecutive ReadOnly runs still reuse fixtures.
		$ShardItems = @()
		$ShardLoads = @()
		for ($i = 0; $i -lt $NumShards; ++$i)
		{
			$ShardItems += ,([System.Collections.Generic.List[object]]::new())
			$ShardLoads += 0.0
		}

		$Blocks = [System.Collections.Generic.List[object]]::new()
		$Grouped = $OrderedScenarios | Group-Object -Property { "$($_.FixtureProfile)|$($_.Access)|$($_.Status)" }
		foreach ($Grp in $Grouped)
		{
			$Items = @($Grp.Group | Sort-Object -Property RelPath)
			$First = $Items[0]
			$IsSupported = ($First.Status -eq "SupportedNow")
			$IsMutate = ($First.Access -eq "Mutate")
			$UnitCost = if ($IsSupported -and $IsMutate) { 12.0 } elseif ($IsSupported) { 5.0 } else { 1.0 }
			$MaxBlock = if ($IsMutate) { 4 } else { 16 }
			for ($Offset = 0; $Offset -lt $Items.Count; $Offset += $MaxBlock)
			{
				$EndIdx = [Math]::Min($Offset + $MaxBlock - 1, $Items.Count - 1)
				$Slice = $Items[$Offset..$EndIdx]
				$Blocks.Add([PSCustomObject]@{
					Weight = $UnitCost * $Slice.Count
					Items  = $Slice
				})
			}
		}

		foreach ($Block in ($Blocks | Sort-Object -Property Weight -Descending))
		{
			$BestShard = 0
			for ($i = 1; $i -lt $NumShards; ++$i)
			{
				if ($ShardLoads[$i] -lt $ShardLoads[$BestShard]) { $BestShard = $i }
			}
			foreach ($Item in $Block.Items)
			{
				$ShardItems[$BestShard].Add($Item)
			}
			$ShardLoads[$BestShard] += $Block.Weight
		}

		for ($i = 0; $i -lt $NumShards; ++$i)
		{
			$Bucket = [System.Collections.Generic.List[string]]::new()
			foreach ($Item in ($ShardItems[$i] | Sort-Object -Property FixtureProfile, Access, RelPath))
			{
				$Bucket.Add($Item.RelPath)
			}
			$Buckets += ,$Bucket
		}
	}

	$ShardSeq = 0
	foreach ($Bucket in $Buckets)
	{
		if ($Bucket.Count -eq 0) { continue }
		if ($TierName -ne "Editor")
		{
			# Guard against Windows 32KB environment variable limit on AS_CODEMODE_INPUT_JSON
			$SubBatch = [System.Collections.Generic.List[string]]::new()
			$ApproxBytes = 256
			foreach ($RelPath in $Bucket)
			{
				if ($SubBatch.Count -gt 0 -and ($ApproxBytes + $RelPath.Length + 6) -gt 24000)
				{
					$Shards.Add([PSCustomObject]@{
						ShardId = ("{0}_{1}" -f $TierName.ToLowerInvariant(), $ShardSeq)
						Tier    = $TierName
						Files   = @($SubBatch)
					})
					$ShardSeq++
					$SubBatch = [System.Collections.Generic.List[string]]::new()
					$ApproxBytes = 256
				}
				$SubBatch.Add($RelPath)
				$ApproxBytes += ($RelPath.Length + 6)
			}
			if ($SubBatch.Count -gt 0)
			{
				$Shards.Add([PSCustomObject]@{
					ShardId = ("{0}_{1}" -f $TierName.ToLowerInvariant(), $ShardSeq)
					Tier    = $TierName
					Files   = @($SubBatch)
				})
				$ShardSeq++
			}
		}
		else
		{
			$Shards.Add([PSCustomObject]@{
				ShardId = ("{0}_{1}" -f $TierName.ToLowerInvariant(), $ShardSeq)
				Tier    = $TierName
				Files   = @($Bucket)
			})
			$ShardSeq++
		}
	}
	return $Shards
}

# Master outcome store keyed by relative path
$RecordedOutcomes = @{}
$AllCheckLines = [System.Collections.Generic.List[string]]::new()
$ShardDiagnostics = [System.Collections.Generic.List[object]]::new()

function Add-SyntheticOutcome([string]$TierName, [string]$ShardId, [string]$FileRelPath, [string]$Outcome, [string]$Reason, [string]$LogPath)
{
	$Meta = $ScenarioMetaByPath[$FileRelPath]
	$StatusVal = if ($null -ne $Meta) { $Meta.Status } else { "Unknown" }
	$ProfileVal = if ($null -ne $Meta) { $Meta.FixtureProfile } else { "Unknown" }
	$AccessVal = if ($null -ne $Meta) { $Meta.Access } else { "ReadOnly" }
	$CapsVal = if ($null -ne $Meta) { @($Meta.Caps) } else { @() }

	$Record = [PSCustomObject]@{
		file             = $FileRelPath
		tier             = $TierName
		shardId          = $ShardId
		status           = $StatusVal
		fixtureProfile   = $ProfileVal
		access           = $AccessVal
		expectedOutcome  = if ($null -ne $Meta) { $Meta.ExpectedOutcome } else { "ExecPassed" }
		compileOnly      = $false
		outcome          = $Outcome
		passed           = $false
		resultCode       = $Outcome
		totalMs          = 0.0
		undoVerified     = $false
		caps             = $CapsVal
		diagnostics      = @()
		exception        = $Reason
		missingSymbols   = @()
		timing           = [PSCustomObject]@{ preprocessMs = 0.0; compileMs = 0.0; executeMs = 0.0; totalMs = 0.0 }
		checks           = @()
		artifacts        = @($LogPath)
		capturedLogs     = @($Reason)
	}
	$RecordedOutcomes[$FileRelPath] = $Record

	$CheckJson = ([PSCustomObject]@{
		shardId                   = $ShardId
		tier                      = $TierName
		file                      = $FileRelPath
		status                    = $StatusVal
		profile                   = $ProfileVal
		outcome                   = $Outcome
		passed                    = $false
		resultCode                = $Outcome
		totalMs                   = 0.0
		failedCheckCount          = 1
		lingeringExternalRefCount = 0
		reason                    = $Reason
	}) | ConvertTo-Json -Compress
	$AllCheckLines.Add($CheckJson)
}

function Start-WorkerAttempt($WorkerState)
{
	$WorkerState.Attempt++
	$AttemptTag = "{0}_attempt{1}" -f $WorkerState.ShardId, $WorkerState.Attempt
	$WorkerTempDir = Join-Path $TempWorkDir ("worker-tmp-{0}" -f $AttemptTag)
	New-Item -ItemType Directory -Force -Path $WorkerTempDir | Out-Null

	$CheckpointRel = "checkpoints/{0}.jsonl" -f $AttemptTag
	$ChecksRel = "checks/checks_shard_{0}.jsonl" -f $AttemptTag
	$CheckpointFull = Join-Path $IterDir ($CheckpointRel.Replace('/', '\'))
	$ChecksFull = Join-Path $IterDir ($ChecksRel.Replace('/', '\'))
	$OutputJsonFull = Join-Path $LogsDir ("{0}_output.json" -f $AttemptTag)
	if (Test-Path -LiteralPath $CheckpointFull) { Remove-Item -LiteralPath $CheckpointFull -Force -ErrorAction SilentlyContinue }
	if (Test-Path -LiteralPath $ChecksFull) { Remove-Item -LiteralPath $ChecksFull -Force -ErrorAction SilentlyContinue }
	if (Test-Path -LiteralPath $OutputJsonFull) { Remove-Item -LiteralPath $OutputJsonFull -Force -ErrorAction SilentlyContinue }

	$PayloadObj = [ordered]@{
		shardId         = $WorkerState.ShardId
		tier            = $WorkerState.Tier
		files           = @($WorkerState.RemainingFiles)
		checkpointPath  = $CheckpointRel
		checksPath      = $ChecksRel
		baseline        = $Baseline.IsPresent
		withScreenshots = $WithScreenshots.IsPresent
		reuseFixture    = (-not $NoReuseFixture.IsPresent)
		smokeCrashFile  = if ($EnableSmokeCrashHooks) { $SmokeCrashFile } else { "" }
		smokeHangFile   = if ($EnableSmokeCrashHooks) { $SmokeHangFile } else { "" }
	}
	$PayloadJson = $PayloadObj | ConvertTo-Json -Depth 5 -Compress

	$Psi = New-Object System.Diagnostics.ProcessStartInfo
	$Psi.WorkingDirectory = $WorkerTempDir
	$Psi.UseShellExecute = $false
	$Psi.CreateNoWindow = $true
	$Psi.Environment["TEMP"] = $WorkerTempDir
	$Psi.Environment["TMP"] = $WorkerTempDir

	$LogPath = ""
	$StdOutTask = $null
	$StdErrTask = $null

	if ($WorkerState.Tier -eq "Editor")
	{
		$InputJsonPath = Join-Path $WorkerTempDir "shard_input.json"
		[System.IO.File]::WriteAllText($InputJsonPath, $PayloadJson, [System.Text.UTF8Encoding]::new($false))
		$LogPath = Join-Path $LogsDir ("{0}_editor.log" -f $AttemptTag)

		$Psi.FileName = $EditorCmdExe
		$EditorArgs = @(
			$ProjectFile,
			"-run=AngelscriptCodeMode",
			"-Script=$HarnessScript",
			"-LibRoot=$LibRoot",
			"-InputJsonFile=$InputJsonPath",
			"-OutputJson=$OutputJsonFull",
			"-ArtifactDir=$IterDir",
			"-as-force-preprocess-editor-code",
			"-Unattended",
			"-NoSplash",
			"-NoP4",
			"-NoLiveCoding",
			"-NoAssetRegistryCacheWrite",
			"-NoAngelscriptCache",
			"-NoStdoutLog",
			"-CrashForUAT",
			"-NoCrashDialog",
			"-NoSound",
			"-AbsLog=$LogPath"
		)
		if ($WithScreenshots)
		{
			$EditorArgs += "-AllowCommandletRendering"
			$EditorArgs += "-RenderOffscreen"
		}
		else
		{
			$EditorArgs += "-NullRHI"
		}
		foreach ($Arg in $EditorArgs)
		{
			[void]$Psi.ArgumentList.Add($Arg)
		}
	}
	else
	{
		$ExePath = if ($WorkerState.Tier -eq "Shared") { $BindTestsExe } else { $GameTestsExe }
		$LogPath = Join-Path $LogsDir ("{0}_stdout.log" -f $AttemptTag)
		$Psi.FileName = $ExePath
		[void]$Psi.ArgumentList.Add("[CodeModeRunner]")
		$Psi.RedirectStandardOutput = $true
		$Psi.RedirectStandardError = $true
		$Psi.Environment["AS_CODEMODE_SCRIPT"] = $HarnessScript
		$Psi.Environment["AS_CODEMODE_LIB_ROOT"] = $LibRoot
		$Psi.Environment["AS_CODEMODE_CORPUS_ROOT"] = (Join-Path $PluginRoot "Tests\TestCode")
		$Psi.Environment["AS_CODEMODE_INPUT_JSON"] = $PayloadJson
		$Psi.Environment["AS_CODEMODE_ARTIFACT_DIR"] = $IterDir
		$Psi.Environment["AS_CODEMODE_OUTPUT_JSON"] = $OutputJsonFull
	}

	$Proc = New-Object System.Diagnostics.Process
	$Proc.StartInfo = $Psi
	[void]$Proc.Start()

	if ($WorkerState.Tier -ne "Editor")
	{
		$StdOutTask = $Proc.StandardOutput.ReadToEndAsync()
		$StdErrTask = $Proc.StandardError.ReadToEndAsync()
	}

	$WorkerState.Process = $Proc
	$WorkerState.StdOutTask = $StdOutTask
	$WorkerState.StdErrTask = $StdErrTask
	$WorkerState.WorkerTempDir = $WorkerTempDir
	$WorkerState.CheckpointFull = $CheckpointFull
	$WorkerState.ChecksFull = $ChecksFull
	$WorkerState.LogPath = $LogPath
	$WorkerState.CheckpointLineCount = 0
	$WorkerState.Phase = "Starting"
	$WorkerState.PhaseSinceUtc = [DateTime]::UtcNow
	$WorkerState.CurrentFile = ""
	$WorkerState.ShardCompleteSeen = $false
	$WorkerState.ShardCompleteUtc = $null
	$WorkerState.KilledAfterComplete = $false
}

function Process-CheckpointLines($WorkerState)
{
	if (-not (Test-Path -LiteralPath $WorkerState.CheckpointFull)) { return }
	$Lines = $null
	try
	{
		# Open with FileShare.ReadWrite so we never collide with the worker's fflush writes
		$Fs = [System.IO.File]::Open($WorkerState.CheckpointFull, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite)
		try
		{
			$Sr = [System.IO.StreamReader]::new($Fs, [System.Text.Encoding]::UTF8)
			$AllLines = [System.Collections.Generic.List[string]]::new()
			while (-not $Sr.EndOfStream)
			{
				$AllLines.Add($Sr.ReadLine())
			}
			$Lines = $AllLines
		}
		finally
		{
			$Fs.Dispose()
		}
	}
	catch
	{
		return
	}

	if ($null -eq $Lines -or $Lines.Count -le $WorkerState.CheckpointLineCount) { return }

	for ($i = $WorkerState.CheckpointLineCount; $i -lt $Lines.Count; ++$i)
	{
		$RawLine = $Lines[$i]
		if ([string]::IsNullOrWhiteSpace($RawLine)) { continue }
		$Ev = $null
		try { $Ev = $RawLine | ConvertFrom-Json -ErrorAction Stop } catch { continue }

		$EventType = [string](Get-ObjProp $Ev "event" "")
		$FileVal = [string](Get-ObjProp $Ev "file" "")
		$Now = [DateTime]::UtcNow

		switch ($EventType)
		{
			"worker_ready"
			{
				$WorkerState.Phase = "WorkerReady"
				$WorkerState.PhaseSinceUtc = $Now
			}
			"fixture_start"
			{
				$WorkerState.Phase = "InFixture"
				$WorkerState.PhaseSinceUtc = $Now
				$WorkerState.CurrentFile = $FileVal
			}
			"fixture_ready"
			{
				$WorkerState.Phase = "FixtureReady"
				$WorkerState.PhaseSinceUtc = $Now
				$WorkerState.CurrentFile = $FileVal
				$WorkerState.ConsecutiveFixtureCrashes = 0
			}
			"scenario_start"
			{
				$WorkerState.Phase = "InScenario"
				$WorkerState.PhaseSinceUtc = $Now
				$WorkerState.CurrentFile = $FileVal
			}
			"scenario_end"
			{
				$WorkerState.Phase = "InTeardown"
				$WorkerState.PhaseSinceUtc = $Now
				$WorkerState.CurrentFile = $FileVal
				$WorkerState.ConsecutiveFixtureCrashes = 0

				$ChildRes = Get-ObjProp $Ev "result" $null
				$RawDiags = @(Get-ObjProp $ChildRes "diagnostics" @())
				$MissingSyms = @(Extract-MissingSymbols $RawDiags)
				$CompactDiags = [System.Collections.Generic.List[object]]::new()
				$DiagLimit = [Math]::Min($RawDiags.Count, 10)
				for ($dIdx = 0; $dIdx -lt $DiagLimit; ++$dIdx)
				{
					$D = $RawDiags[$dIdx]
					$RawMsg = [string](Get-ObjProp $D "message" "")
					$FirstLine = ($RawMsg -split "`r?`n")[0].Trim()
					if ($FirstLine.Length -gt 240) { $FirstLine = $FirstLine.Substring(0, 240) + "..." }
					$CompactDiags.Add([PSCustomObject]@{
						userRow  = [int](Get-ObjProp $D "userRow" 0)
						row      = [int](Get-ObjProp $D "row" 0)
						column   = [int](Get-ObjProp $D "column" 0)
						bIsError = [bool](Get-ObjProp $D "bIsError" $true)
						message  = $FirstLine
					})
				}
				$RawLogs = @(Get-ObjProp $ChildRes "capturedLogs" @())
				$CompactLogs = @($RawLogs | Select-Object -First 16)
				$ExcMsg = [string](Get-ObjProp $ChildRes "exceptionMessage" "")
				$ErrMsg = [string](Get-ObjProp $ChildRes "errorMessage" "")
				if ([string]::IsNullOrWhiteSpace($ExcMsg)) { $ExcMsg = $ErrMsg }
				$TimingObj = Get-ObjProp $ChildRes "timing" ([PSCustomObject]@{ preprocessMs = 0.0; compileMs = 0.0; executeMs = 0.0; totalMs = [double](Get-ObjProp $Ev "totalMs" 0.0) })
				$ArtifactsList = [System.Collections.Generic.List[string]]::new()
				foreach ($A in @(Get-ObjProp $ChildRes "writtenArtifacts" @())) { $ArtifactsList.Add([string]$A) }
				$SnapArt = [string](Get-ObjProp $Ev "snapshotArtifact" "")
				if (-not [string]::IsNullOrWhiteSpace($SnapArt)) { $ArtifactsList.Add($SnapArt) }

				$Rec = [PSCustomObject]@{
					file            = $FileVal
					tier            = $WorkerState.Tier
					shardId         = $WorkerState.ShardId
					status          = [string](Get-ObjProp $Ev "status" "Unknown")
					fixtureProfile  = [string](Get-ObjProp $Ev "profile" "")
					access          = [string](Get-ObjProp $Ev "access" "ReadOnly")
					expectedOutcome = [string](Get-ObjProp $Ev "expectedOutcome" "ExecPassed")
					compileOnly     = [bool](Get-ObjProp $Ev "compileOnly" $false)
					outcome         = [string](Get-ObjProp $Ev "outcome" "Unknown")
					passed          = [bool](Get-ObjProp $Ev "passed" $false)
					resultCode      = [string](Get-ObjProp $Ev "resultCode" "Unknown")
					totalMs         = [double](Get-ObjProp $Ev "totalMs" 0.0)
					undoVerified    = [bool](Get-ObjProp $Ev "undoVerified" $false)
					caps            = @(Get-ObjProp $Ev "caps" @())
					diagnostics     = @($CompactDiags)
					exception       = $ExcMsg
					missingSymbols  = $MissingSyms
					timing          = $TimingObj
					checks          = @(Get-ObjProp $ChildRes "checks" @())
					artifacts       = @($ArtifactsList)
					capturedLogs    = $CompactLogs
				}
				$RecordedOutcomes[$FileVal] = $Rec
				[void]$WorkerState.CompletedFiles.Add($FileVal)
			}
			"teardown_end"
			{
				$WorkerState.Phase = "WorkerReady"
				$WorkerState.PhaseSinceUtc = $Now
				$WorkerState.CurrentFile = ""
			}
			"shard_complete"
			{
				$WorkerState.Phase = "Completed"
				$WorkerState.PhaseSinceUtc = $Now
				$WorkerState.ShardCompleteSeen = $true
				$WorkerState.ShardCompleteUtc = $Now
			}
		}
	}

	$WorkerState.CheckpointLineCount = $Lines.Count
}

function Finalize-WorkerAttemptLogsAndTemp($WorkerState, [bool]$DeleteTempDir)
{
	if ($WorkerState.Tier -ne "Editor")
	{
		try
		{
			if ($null -ne $WorkerState.StdOutTask)
			{
				$StdOut = $WorkerState.StdOutTask.GetAwaiter().GetResult()
				[System.IO.File]::WriteAllText($WorkerState.LogPath, $StdOut, [System.Text.UTF8Encoding]::new($false))
			}
			if ($null -ne $WorkerState.StdErrTask)
			{
				$StdErr = $WorkerState.StdErrTask.GetAwaiter().GetResult()
				$ErrPath = $WorkerState.LogPath -replace '_stdout\.log$', '_stderr.log'
				[System.IO.File]::WriteAllText($ErrPath, $StdErr, [System.Text.UTF8Encoding]::new($false))
			}
		}
		catch {}
	}

	if (Test-Path -LiteralPath $WorkerState.ChecksFull)
	{
		try
		{
			foreach ($Line in [System.IO.File]::ReadAllLines($WorkerState.ChecksFull))
			{
				if (-not [string]::IsNullOrWhiteSpace($Line))
				{
					$AllCheckLines.Add($Line)
				}
			}
		}
		catch {}
	}

	if ($DeleteTempDir -and -not [string]::IsNullOrWhiteSpace($WorkerState.WorkerTempDir) -and (Test-Path -LiteralPath $WorkerState.WorkerTempDir))
	{
		Remove-Item -Recurse -Force -LiteralPath $WorkerState.WorkerTempDir -ErrorAction SilentlyContinue
	}
}

function Run-AllTierShards([hashtable]$TierGroupsMap, [hashtable]$TierMaxJobsMap)
{
	$TierOrder = @("Shared", "Game", "Editor")
	$TierPending = @{}
	$TierActiveCount = @{}

	foreach ($TName in $TierOrder)
	{
		$TierPending[$TName] = [System.Collections.Generic.Queue[object]]::new()
		$TierActiveCount[$TName] = 0
		$Scenarios = @($TierGroupsMap[$TName])
		if ($Scenarios.Count -eq 0) { continue }
		$MaxJobs = [int]$TierMaxJobsMap[$TName]
		$Shards = Build-TierShards -TierName $TName -Scenarios $Scenarios -MaxJobs $MaxJobs
		Write-Host ("[RunCodeModeTests] Queued tier '{0}': {1} scenarios across {2} shard(s) (max concurrency {3})" -f `
			$TName, $Scenarios.Count, $Shards.Count, $MaxJobs)

		foreach ($Shard in $Shards)
		{
			$TierPending[$TName].Enqueue([PSCustomObject]@{
				ShardId                   = $Shard.ShardId
				Tier                      = $TName
				AllFiles                  = @($Shard.Files)
				RemainingFiles            = [System.Collections.Generic.List[string]]::new([string[]]@($Shard.Files))
				CompletedFiles            = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)
				Attempt                   = 0
				ConsecutiveFixtureCrashes = 0
				Process                   = $null
				StdOutTask                = $null
				StdErrTask                = $null
				WorkerTempDir             = ""
				CheckpointFull            = ""
				ChecksFull                = ""
				LogPath                   = ""
				CheckpointLineCount       = 0
				Phase                     = "Pending"
				PhaseSinceUtc             = [DateTime]::UtcNow
				CurrentFile               = ""
				ShardCompleteSeen         = $false
				ShardCompleteUtc          = $null
				KilledAfterComplete       = $false
			})
		}
	}

	$ActiveWorkers = [System.Collections.Generic.List[object]]::new()

	while ($ActiveWorkers.Count -gt 0 -or $TierPending["Shared"].Count -gt 0 -or $TierPending["Game"].Count -gt 0 -or $TierPending["Editor"].Count -gt 0)
	{
		foreach ($TName in $TierOrder)
		{
			$Queue = $TierPending[$TName]
			$MaxJobs = [int]$TierMaxJobsMap[$TName]
			while ($TierActiveCount[$TName] -lt $MaxJobs -and $Queue.Count -gt 0)
			{
				$Next = $Queue.Dequeue()
				if ($Next.RemainingFiles.Count -eq 0) { continue }
				Start-WorkerAttempt $Next
				$ActiveWorkers.Add($Next)
				$TierActiveCount[$TName]++
			}
		}

		Start-Sleep -Milliseconds 250

		for ($wIdx = $ActiveWorkers.Count - 1; $wIdx -ge 0; --$wIdx)
		{
			$W = $ActiveWorkers[$wIdx]
			Process-CheckpointLines $W

			$Now = [DateTime]::UtcNow
			$ElapsedPhaseSec = ($Now - $W.PhaseSinceUtc).TotalSeconds
			$TimedOut = $false
			$TimeoutReason = ""

			if (-not $W.Process.HasExited)
			{
				$W.Process.Refresh()
			}

			if (-not $W.Process.HasExited)
			{
				if ($W.ShardCompleteSeen)
				{
					if (($Now - $W.ShardCompleteUtc).TotalSeconds -ge $PostShardCompleteGraceSec)
					{
						Write-Warning ("[RunCodeModeTests] Worker {0} (PID {1}) hung >{2}s after shard_complete; killing shutdown process tree." -f `
							$W.ShardId, $W.Process.Id, [int]$PostShardCompleteGraceSec)
						Kill-ProcessTree $W.Process.Id
						$W.Process.WaitForExit(5000) | Out-Null
						$W.KilledAfterComplete = $true
					}
				}
				elseif ($W.Phase -eq "Starting" -and $ElapsedPhaseSec -ge $StartupTimeoutSec)
				{
					$TimedOut = $true
					$TimeoutReason = "Worker startup exceeded ${StartupTimeoutSec}s timeout."
				}
				elseif (($W.Phase -eq "InFixture" -or $W.Phase -eq "InTeardown") -and $ElapsedPhaseSec -ge $EffectiveFixtureTimeoutSec)
				{
					$TimedOut = $true
					$TimeoutReason = "Fixture phase '$($W.Phase)' exceeded ${EffectiveFixtureTimeoutSec}s timeout."
				}
				elseif ($W.Phase -eq "InScenario" -and $ElapsedPhaseSec -ge $EffectiveScenarioTimeoutSec)
				{
					$TimedOut = $true
					$TimeoutReason = "Scenario execution exceeded ${EffectiveScenarioTimeoutSec}s watchdog timeout."
				}

				if ($TimedOut)
				{
					Write-Warning ("[RunCodeModeTests] Worker {0} (PID {1}) timed out in phase '{2}' on '{3}': {4}" -f `
						$W.ShardId, $W.Process.Id, $W.Phase, $W.CurrentFile, $TimeoutReason)
					Kill-ProcessTree $W.Process.Id
					$W.Process.WaitForExit(5000) | Out-Null
				}
			}

			if ($W.Process.HasExited -or $TimedOut -or $W.KilledAfterComplete)
			{
				# Drain any final flushed checkpoint lines after exit
				Process-CheckpointLines $W
				$ExitCode = if ($W.KilledAfterComplete) { 0 } else { $W.Process.ExitCode }

				# UE Commandlet returns exit code 1 whenever any UE_LOG Error occurred during
				# negative/failing child snippets even when UAngelscriptCodeModeCommandlet::Main
				# returned 0 and emitted shard_complete.
				$IsCleanComplete = $W.ShardCompleteSeen -and (
					$W.KilledAfterComplete -or
					$ExitCode -eq 0 -or
					($W.Tier -eq "Editor" -and $ExitCode -eq 1) -or
					($W.Tier -ne "Editor" -and $ExitCode -eq $Catch2WindowsExitCode)
				)

				Finalize-WorkerAttemptLogsAndTemp -WorkerState $W -DeleteTempDir $true
				$ActiveWorkers.RemoveAt($wIdx)
				$TierActiveCount[$W.Tier]--

				if ($IsCleanComplete)
				{
					$ShardDiagnostics.Add([PSCustomObject]@{
						shardId             = $W.ShardId
						tier                = $W.Tier
						attempts            = $W.Attempt
						exitCode            = $ExitCode
						killedAfterComplete = $W.KilledAfterComplete
						status              = "Completed"
					})
					Write-Host ("[RunCodeModeTests] Shard {0} completed cleanly (attempt {1}, exit {2}, postCompleteKill={3})." -f `
						$W.ShardId, $W.Attempt, $ExitCode, $W.KilledAfterComplete)
					continue
				}

				# Determine which file to attribute the crash/hang to
				$CulpritFile = $W.CurrentFile
				if ([string]::IsNullOrWhiteSpace($CulpritFile) -or $W.CompletedFiles.Contains($CulpritFile))
				{
					foreach ($Cand in $W.RemainingFiles)
					{
						if (-not $W.CompletedFiles.Contains($Cand))
						{
							$CulpritFile = $Cand
							break
						}
					}
				}

				if (-not [string]::IsNullOrWhiteSpace($CulpritFile))
				{
					$IsFixturePhase = ($W.Phase -eq "Starting" -or $W.Phase -eq "InFixture")
					$CrashOutcome = if ($TimedOut) { "NativeHang" } elseif ($IsFixturePhase) { "FixtureCrash" } else { "ProcessCrash" }
					$Reason = if ($TimedOut)
					{
						$TimeoutReason
					}
					else
					{
						"Worker $($W.ShardId) exited unexpectedly (code $ExitCode) during phase '$($W.Phase)' on '$CulpritFile'. Log: $($W.LogPath)"
					}

					Write-Warning ("[RunCodeModeTests] Attributing {0} to '{1}' ({2})" -f $CrashOutcome, $CulpritFile, $Reason)
					Add-SyntheticOutcome -TierName $W.Tier -ShardId $W.ShardId -FileRelPath $CulpritFile -Outcome $CrashOutcome -Reason $Reason -LogPath $W.LogPath
					[void]$W.CompletedFiles.Add($CulpritFile)

					if ($IsFixturePhase)
					{
						$W.ConsecutiveFixtureCrashes++
					}
					else
					{
						$W.ConsecutiveFixtureCrashes = 0
					}
				}

				# Rebuild RemainingFiles excluding already-completed/attributed files
				$NextRemaining = [System.Collections.Generic.List[string]]::new()
				foreach ($F in $W.RemainingFiles)
				{
					if (-not $W.CompletedFiles.Contains($F))
					{
						$NextRemaining.Add($F)
					}
				}
				$W.RemainingFiles = $NextRemaining

				if ($W.RemainingFiles.Count -eq 0)
				{
					$ShardDiagnostics.Add([PSCustomObject]@{
						shardId             = $W.ShardId
						tier                = $W.Tier
						attempts            = $W.Attempt
						exitCode            = $ExitCode
						killedAfterComplete = $false
						status              = "CompletedWithRecovery"
					})
				}
				elseif ($W.ConsecutiveFixtureCrashes -ge $MaxConsecutiveFixtureCrashes)
				{
					Write-Warning ("[RunCodeModeTests] Shard {0} hit {1} consecutive fixture/startup crashes; tripping circuit breaker for {2} remaining file(s)." -f `
						$W.ShardId, $W.ConsecutiveFixtureCrashes, $W.RemainingFiles.Count)
					foreach ($RemFile in $W.RemainingFiles)
					{
						Add-SyntheticOutcome -TierName $W.Tier -ShardId $W.ShardId -FileRelPath $RemFile -Outcome "FixtureCircuitBreaker" `
							-Reason "Skipped after $MaxConsecutiveFixtureCrashes consecutive fixture/startup crashes in shard $($W.ShardId)." -LogPath $W.LogPath
					}
					$ShardDiagnostics.Add([PSCustomObject]@{
						shardId             = $W.ShardId
						tier                = $W.Tier
						attempts            = $W.Attempt
						exitCode            = $ExitCode
						killedAfterComplete = $false
						status              = "CircuitBreakerTripped"
					})
				}
				else
				{
					Write-Host ("[RunCodeModeTests] Restarting shard {0} with {1} remaining file(s) (attempt {2})." -f `
						$W.ShardId, $W.RemainingFiles.Count, ($W.Attempt + 1))
					$TierPending[$W.Tier].Enqueue($W)
				}
			}
		}
	}
}

# 5. Execute Shared, Game, and Editor tiers concurrently (respecting per-tier max concurrency)
$TotalSw = [System.Diagnostics.Stopwatch]::StartNew()
Run-AllTierShards -TierGroupsMap $TierGroups -TierMaxJobsMap @{
	Shared = $BindJobs
	Game   = $GameJobs
	Editor = $EditorJobs
}
$TotalSw.Stop()

# Clean up _tmp root if empty
if ((Test-Path -LiteralPath $TempWorkDir) -and @(Get-ChildItem -LiteralPath $TempWorkDir -Force -ErrorAction SilentlyContinue).Count -eq 0)
{
	Remove-Item -Force -LiteralPath $TempWorkDir -ErrorAction SilentlyContinue
}

# Verify 100% of targeted files have a recorded outcome (zero silent drops)
foreach ($S in $SelectedScenarios)
{
	if (-not $RecordedOutcomes.ContainsKey($S.RelPath))
	{
		Add-SyntheticOutcome -TierName $S.Tier -ShardId "unrecorded" -FileRelPath $S.RelPath -Outcome "MissingOutcome" `
			-Reason "Scenario finished without emitting a scenario_end or crash record." -LogPath ""
	}
}

# 6. Merge checks.jsonl, failures_iter<N>.json, summary_iter<N>.md, and optional -ReportOut
$MergedChecksPath = Join-Path $IterDir "checks.jsonl"
[System.IO.File]::WriteAllLines($MergedChecksPath, $AllCheckLines, [System.Text.UTF8Encoding]::new($false))

$AllResults = @($SelectedScenarios | ForEach-Object { $RecordedOutcomes[$_.RelPath] })
$PassedResults = @($AllResults | Where-Object { $_.passed })
$FailedResults = @($AllResults | Where-Object { -not $_.passed })

$SupportedNowAll = @($AllResults | Where-Object { $_.status -eq "SupportedNow" })
$SupportedNowPassed = @($SupportedNowAll | Where-Object { $_.passed })
$SupportedNowFailed = @($SupportedNowAll | Where-Object { -not $_.passed })
$PendingBindAll = @($AllResults | Where-Object { $_.status -eq "PendingBind" })
$PendingBindPassed = @($PendingBindAll | Where-Object { $_.passed })

$FailuresPath = Join-Path $IterDir ("failures_iter{0}.json" -f $Iter)
$FailuresPayload = [PSCustomObject]@{
	version                    = 1
	iter                       = $Iter
	generatedUtc               = [DateTime]::UtcNow.ToString("o")
	totalTargeted              = $AllResults.Count
	passed                     = $PassedResults.Count
	failed                     = $FailedResults.Count
	supportedNowTotal          = $SupportedNowAll.Count
	supportedNowPassed         = $SupportedNowPassed.Count
	supportedNowFailed         = $SupportedNowFailed.Count
	pendingBindTotal           = $PendingBindAll.Count
	pendingBindPassed          = $PendingBindPassed.Count
	catalogUnitFixturesSkipped = $CatalogUnitFixtures.Count
	catalogUnitFixtures        = @($CatalogUnitFixtures)
	failures                   = $FailedResults
}
[System.IO.File]::WriteAllText($FailuresPath, ($FailuresPayload | ConvertTo-Json -Depth 6 -Compress), [System.Text.UTF8Encoding]::new($false))

# Build Top 30 root-cause buckets for summary_iter<N>.md
$RootCauseCounts = @{}
foreach ($Fail in $FailedResults)
{
	$Key = "{0}::{1}" -f $Fail.outcome, $Fail.resultCode
	if ($Fail.missingSymbols.Count -gt 0)
	{
		$Key = "{0}::MissingSymbol:{1}" -f $Fail.outcome, $Fail.missingSymbols[0]
	}
	elseif (-not [string]::IsNullOrWhiteSpace($Fail.exception))
	{
		$FirstLine = ($Fail.exception -split "`r?`n")[0].Trim()
		if ($FirstLine.Length -gt 80) { $FirstLine = $FirstLine.Substring(0, 80) }
		$Key = "{0}::{1}" -f $Fail.outcome, $FirstLine
	}
	if ($RootCauseCounts.ContainsKey($Key)) { $RootCauseCounts[$Key]++ } else { $RootCauseCounts[$Key] = 1 }
}
$TopRootCauses = @($RootCauseCounts.GetEnumerator() | Sort-Object Value -Descending | Select-Object -First 30)

$SummaryPath = Join-Path $IterDir ("summary_iter{0}.md" -f $Iter)
$Sb = [System.Text.StringBuilder]::new()
[void]$Sb.AppendLine("# Code Mode Verification Summary (Iteration $Iter)")
[void]$Sb.AppendLine("")
[void]$Sb.AppendLine("- **Generated (UTC)**: $([DateTime]::UtcNow.ToString('o'))")
[void]$Sb.AppendLine("- **Mode**: Baseline=$($Baseline.IsPresent), StrictSupportedNow=$($StrictSupportedNow.IsPresent), ReuseFixture=$(-not $NoReuseFixture.IsPresent), WithScreenshots=$($WithScreenshots.IsPresent), SmokeCrashRecovery=$($SmokeCrashRecovery.IsPresent)")
[void]$Sb.AppendLine("- **Wall Clock**: $([Math]::Round($TotalSw.Elapsed.TotalSeconds, 2))s")
[void]$Sb.AppendLine("- **Targeted Scenarios**: $($AllResults.Count) (Passed: $($PassedResults.Count), Failed: $($FailedResults.Count))")
[void]$Sb.AppendLine("- **SupportedNow**: $($SupportedNowPassed.Count)/$($SupportedNowAll.Count) passed ($($SupportedNowFailed.Count) failed)")
[void]$Sb.AppendLine("- **PendingBind**: $($PendingBindPassed.Count)/$($PendingBindAll.Count) compile/exec passed")
[void]$Sb.AppendLine("- **CatalogUnitFixtures (Protected, Skipped)**: $($CatalogUnitFixtures.Count)")
[void]$Sb.AppendLine("")
[void]$Sb.AppendLine("## Tier Breakdown")
[void]$Sb.AppendLine("")
[void]$Sb.AppendLine("| Tier | Targeted | Passed | Failed |")
[void]$Sb.AppendLine("|------|----------|--------|--------|")
foreach ($TName in @("Shared", "Game", "Editor"))
{
	$TAll = @($AllResults | Where-Object { $_.tier -eq $TName })
	$TPass = @($TAll | Where-Object { $_.passed })
	$TFail = @($TAll | Where-Object { -not $_.passed })
	[void]$Sb.AppendLine("| $TName | $($TAll.Count) | $($TPass.Count) | $($TFail.Count) |")
}
[void]$Sb.AppendLine("")
[void]$Sb.AppendLine("## Top 30 Failure Root Causes")
[void]$Sb.AppendLine("")
if ($TopRootCauses.Count -eq 0)
{
	[void]$Sb.AppendLine("_No failures recorded._")
}
else
{
	[void]$Sb.AppendLine("| Count | Root Cause |")
	[void]$Sb.AppendLine("|-------|------------|")
	foreach ($Entry in $TopRootCauses)
	{
		$SafeKey = ($Entry.Key -replace '\|', '\|')
		[void]$Sb.AppendLine("| $($Entry.Value) | ``$SafeKey`` |")
	}
}
[void]$Sb.AppendLine("")
[void]$Sb.AppendLine("## Evidence Index")
[void]$Sb.AppendLine("")
[void]$Sb.AppendLine("- Failures JSON: ``$FailuresPath``")
[void]$Sb.AppendLine("- Checks JSONL: ``$MergedChecksPath``")
[void]$Sb.AppendLine("- Checkpoints: ``$CheckpointsDir``")
[void]$Sb.AppendLine("- Logs: ``$LogsDir``")
[void]$Sb.AppendLine("- Snapshots: ``$SnapshotsDir``")
[void]$Sb.AppendLine("- Screenshots: ``$ScreenshotsDir``")
[System.IO.File]::WriteAllText($SummaryPath, $Sb.ToString(), [System.Text.UTF8Encoding]::new($false))

# Evaluate SmokeCrashRecovery assertions if enabled
$SmokeReport = $null
$SmokePassed = $true
if ($SmokeCrashRecovery)
{
	$CrashRec = $RecordedOutcomes[$SmokeCrashFile]
	$HangRec = $RecordedOutcomes[$SmokeHangFile]
	$OtherRecs = @($AllResults | Where-Object { $_.file -ne $SmokeCrashFile -and $_.file -ne $SmokeHangFile })
	$AllOthersCompleted = ($OtherRecs.Count -ge 2) -and (@($OtherRecs | Where-Object { $_.outcome -in @("ProcessCrash", "NativeHang", "Missing") }).Count -eq 0)
	$AllOthersPassed = ($OtherRecs.Count -ge 2) -and (@($OtherRecs | Where-Object { -not $_.passed }).Count -eq 0)
	$CrashAttributed = ($null -ne $CrashRec -and $CrashRec.outcome -eq "ProcessCrash")
	$HangAttributed = ($null -ne $HangRec -and $HangRec.outcome -eq "NativeHang")
	$SmokePassed = $CrashAttributed -and $HangAttributed -and $AllOthersCompleted
	$SmokeReport = [PSCustomObject]@{
		passed             = $SmokePassed
		smokeCrashFile     = $SmokeCrashFile
		crashOutcome       = if ($null -ne $CrashRec) { $CrashRec.outcome } else { "Missing" }
		crashAttributed    = $CrashAttributed
		smokeHangFile      = $SmokeHangFile
		hangOutcome        = if ($null -ne $HangRec) { $HangRec.outcome } else { "Missing" }
		hangAttributed     = $HangAttributed
		remainingCompleted = $AllOthersCompleted
		remainingPassed    = $AllOthersPassed
	}
}

$ReportObj = [PSCustomObject]@{
	version                    = 1
	iter                       = $Iter
	tier                       = $Tier
	baseline                   = $Baseline.IsPresent
	strictSupportedNow         = $StrictSupportedNow.IsPresent
	reuseFixture               = (-not $NoReuseFixture.IsPresent)
	withScreenshots            = $WithScreenshots.IsPresent
	total                      = $AllResults.Count
	passed                     = $PassedResults.Count
	failed                     = $FailedResults.Count
	supportedNowTotal          = $SupportedNowAll.Count
	supportedNowPassed         = $SupportedNowPassed.Count
	supportedNowFailed         = $SupportedNowFailed.Count
	pendingBindTotal           = $PendingBindAll.Count
	pendingBindPassed          = $PendingBindPassed.Count
	catalogUnitFixturesSkipped = $CatalogUnitFixtures.Count
	durationMs                 = $TotalSw.ElapsedMilliseconds
	artifacts                  = [PSCustomObject]@{
		iterDir      = $IterDir
		failuresJson = $FailuresPath
		summaryMd    = $SummaryPath
		checksJsonl  = $MergedChecksPath
	}
	shards                     = @($ShardDiagnostics)
	smokeCrashRecovery         = $SmokeReport
	failures                   = $FailedResults
}

if (-not [string]::IsNullOrWhiteSpace($ReportOut))
{
	$ReportFull = if ([System.IO.Path]::IsPathRooted($ReportOut)) { $ReportOut } else { Join-Path $WorkspaceRoot $ReportOut }
	$ReportParent = Split-Path -Parent $ReportFull
	if (-not [string]::IsNullOrWhiteSpace($ReportParent))
	{
		New-Item -ItemType Directory -Force -Path $ReportParent | Out-Null
	}
	$ReportObj | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $ReportFull -Encoding UTF8
}

Write-Host ("[RunCodeModeTests] Done Iter={0}: {1}/{2} passed ({3} failed), SupportedNow={4}/{5}, WallClock={6}s" -f `
	$Iter, $PassedResults.Count, $AllResults.Count, $FailedResults.Count, $SupportedNowPassed.Count, $SupportedNowAll.Count, [Math]::Round($TotalSw.Elapsed.TotalSeconds, 2))

if ($SmokeCrashRecovery)
{
	if ($SmokePassed)
	{
		Write-Host "[RunCodeModeTests] SmokeCrashRecovery PASSED: crash and hang attributed cleanly and remaining shard items completed." -ForegroundColor Green
		exit 0
	}
	Write-Error ("[RunCodeModeTests] SmokeCrashRecovery FAILED: {0}" -f ($SmokeReport | ConvertTo-Json -Compress))
	exit 1
}

if ($Baseline)
{
	$ArtifactsValid = (Test-Path -LiteralPath $FailuresPath) -and (Test-Path -LiteralPath $SummaryPath) -and (Test-Path -LiteralPath $MergedChecksPath)
	$MissingCount = @($AllResults | Where-Object { $_.outcome -eq "MissingOutcome" }).Count
	if ($ArtifactsValid -and $MissingCount -eq 0)
	{
		exit 0
	}
	Write-Error "[RunCodeModeTests] Baseline run incomplete: ArtifactsValid=$ArtifactsValid, MissingOutcome=$MissingCount."
	exit 1
}

if ($StrictSupportedNow)
{
	if ($SupportedNowFailed.Count -gt 0)
	{
		Write-Error "[RunCodeModeTests] StrictSupportedNow failed: $($SupportedNowFailed.Count) SupportedNow scenario(s) failed."
		exit 1
	}
	exit 0
}

if ($FailedResults.Count -gt 0)
{
	exit 1
}
exit 0
