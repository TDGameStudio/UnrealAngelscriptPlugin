#Requires -Version 7.0
<#
.SYNOPSIS
    Deterministic static survey of all Authored/CodeMode AngelScript corpus files.

.DESCRIPTION
    Scans 100% of Project/Plugins/Angelscript/Tests/TestCode/Authored/CodeMode/**/*.as
    and produces:
      1. <OutDir>/fixture_requirements.json
      2. <OutDir>/fixture_requirements.md
      3. <OutDir>/task-1.3-cases.json

.PARAMETER CorpusRoot
    Optional path to Authored/CodeMode directory. Defaults to repo-relative
    Project/Plugins/Angelscript/Tests/TestCode/Authored/CodeMode.

.PARAMETER OutDir
    Output directory for generated reports. Defaults to
    Saved/AgentTemp/codemode-context-and-harness.
#>
[CmdletBinding()]
param(
    [string]$CorpusRoot = "",
    [string]$OutDir = "Saved/AgentTemp/codemode-context-and-harness"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

# Resolve paths deterministically relative to repository root (5 levels up from Tools/)
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "../../../../../..")).Path

if ([string]::IsNullOrWhiteSpace($CorpusRoot)) {
    $CorpusRoot = Join-Path $RepoRoot "Project/Plugins/Angelscript/Tests/TestCode/Authored/CodeMode"
} elseif (-not [System.IO.Path]::IsPathRooted($CorpusRoot)) {
    $CorpusRoot = Join-Path $RepoRoot $CorpusRoot
}
$CorpusRoot = (Resolve-Path $CorpusRoot).Path

if (-not [System.IO.Path]::IsPathRooted($OutDir)) {
    $OutDir = Join-Path $RepoRoot $OutDir
}
if (-not (Test-Path -LiteralPath $OutDir)) {
    New-Item -ItemType Directory -Path $OutDir -Force | Out-Null
}

$Stopwatch = [System.Diagnostics.Stopwatch]::StartNew()

# Collect all .as files sorted deterministically by normalized relative path
$AllFiles = [System.IO.Directory]::EnumerateFiles($CorpusRoot, "*.as", [System.IO.SearchOption]::AllDirectories) |
    ForEach-Object {
        $rel = [System.IO.Path]::GetRelativePath($CorpusRoot, $_).Replace('\', '/')
        [PSCustomObject]@{
            FullPath = $_
            RelPath  = $rel
            FileName = [System.IO.Path]::GetFileName($_)
            Stem     = [System.IO.Path]::GetFileNameWithoutExtension($_)
        }
    } |
    Sort-Object -Property RelPath

# Precompiled regexes
$RxTopic        = [regex]::new('@topic[ \t]+([^\r\n]+)', [System.Text.RegularExpressions.RegexOptions]::Compiled)
$RxBegin        = [regex]::new('@begin\s+(\S+)', [System.Text.RegularExpressions.RegexOptions]::Compiled)
$RxBlockComment = [regex]::new('/\*[\s\S]*?\*/', [System.Text.RegularExpressions.RegexOptions]::Compiled)
$RxLineComment  = [regex]::new('//[^\r\n]*', [System.Text.RegularExpressions.RegexOptions]::Compiled)
$RxFirstWord    = [regex]::new('^([A-Z][a-z]+|[A-Z]+(?=[A-Z][a-z]|$))', [System.Text.RegularExpressions.RegexOptions]::Compiled)
$RxMainFunc     = [regex]::new('\bvoid\s+Main\s*\(', [System.Text.RegularExpressions.RegexOptions]::Compiled)
$RxLoop         = [regex]::new('\b(for|while)\s*\(', [System.Text.RegularExpressions.RegexOptions]::Compiled)
$RxEmitOrLog    = [regex]::new('\b(CodeMode::Emit|Print|Log|Warning|Error)\s*\(', [System.Text.RegularExpressions.RegexOptions]::Compiled)

# Concrete UE API / fixture object signals (ordered for deterministic output)
$SignalPatterns = [ordered]@{
    AssetRegistry              = [regex]::new('\b(AssetRegistry|UAssetRegistry|FAssetData|FARFilter|GetAssets|GetAssetByObjectPath|AssetRegistryHelpers)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    GamePathFilter             = [regex]::new('"/Game/|''/Game/|/Game/', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    UStaticMesh                = [regex]::new('\b(UStaticMesh|AStaticMeshActor)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    UStaticMeshComponent       = [regex]::new('\bUStaticMeshComponent\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    USkeletalMesh              = [regex]::new('\b(USkeletalMesh|USkeletalMeshComponent|ASkeletalMeshActor)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    ULightComponent            = [regex]::new('\b(ULightComponent|ULightComponentBase|ALight|URectLightComponent|USkyLightComponent)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    UPointLightComponent       = [regex]::new('\b(UPointLightComponent|APointLight)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    UDirectionalLightComponent = [regex]::new('\b(UDirectionalLightComponent|ADirectionalLight)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    USpotLightComponent        = [regex]::new('\b(USpotLightComponent|ASpotLight)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    ULandscape                 = [regex]::new('\b(ULandscape\w*|ALandscape\w*)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    UCollision                 = [regex]::new('\b(UCollision\w*|UShapeComponent|UBoxComponent|USphereComponent|UCapsuleComponent|GetCollisionProfileName|SetCollisionProfileName|GetCollisionEnabled|SetCollisionEnabled|bGenerateOverlapEvents|BodyInstance)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    LineTraceOrSweep           = [regex]::new('\b(LineTrace\w*|Sweep\w*|BoxTrace\w*|SphereTrace\w*|CapsuleTrace\w*|MultiLineTrace\w*|SingleLineTrace\w*)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    UPhysics                   = [regex]::new('\b(UPhysics\w*|PhysicsAsset|SimulatePhysics|SetSimulatePhysics|IsSimulatingPhysics|AddImpulse|AddForce|AddTorque|UPhysicalMaterial|UPhysicsConstraintComponent)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    UNavigationSystemOrNavMesh = [regex]::new('\b(UNavigationSystem\w*|ANavMesh\w*|UNavArea\w*|ANavigationData|ARecastNavMesh|ANavMeshBoundsVolume)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    UMaterialOrMID             = [regex]::new('\b(UMaterial|UMaterialInstance|UMaterialInstanceDynamic|UMaterialInstanceConstant|UMaterialInterface|CreateDynamicMaterialInstance)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    UBlueprint                 = [regex]::new('\b(UBlueprint|UBlueprintGeneratedClass|UAnimBlueprint|UWidgetBlueprint)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    UDataTable                 = [regex]::new('\bUDataTable\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    UDataAsset                 = [regex]::new('\b(UDataAsset|UPrimaryDataAsset)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    UUserWidgetOrWidget        = [regex]::new('\b(UUserWidget|UWidget\w*)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    EditorSelectionOrSubsystem = [regex]::new('\b(GetSelectedActors|GetSelectedAssets|UEditorActorSubsystem|UEditorAssetSubsystem|UEditorAssetLibrary|UEditorLevelLibrary)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    EditorModify               = [regex]::new('(CodeMode::Editor::Modify\b|\.Modify\s*\()', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    CodeModeSession            = [regex]::new('\bCodeMode::Session(?:::|\w*)\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    CodeModeGetInputJson       = [regex]::new('\bCodeMode::GetInputJson\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    SpawnActor                 = [regex]::new('\bSpawnActor\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
    GetAllActorsOfClass        = [regex]::new('\bGetAllActorsOfClass\b', [System.Text.RegularExpressions.RegexOptions]::Compiled)
}
$SignalKeys = @($SignalPatterns.Keys)

# Global counters and collections
$TotalFiles = 0
$SupportedNowCount = 0
$PendingBindCount = 0
$CatalogUnitFixturesCount = 0
$UnclassifiedFiles = [System.Collections.Generic.List[string]]::new()
$CatalogUnitFixtureFiles = [System.Collections.Generic.List[string]]::new()
$NegativeFiles = [System.Collections.Generic.List[object]]::new()

$AuditFilenameFiles = [System.Collections.Generic.List[string]]::new()
$AuditBeginTags = [System.Collections.Generic.List[object]]::new()
$AuditBeginTagDistinct = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)
$AuditCapTagCounts = @{}
$AllCapTagCounts = @{}
$Over40CharFiles = [System.Collections.Generic.List[object]]::new()

$GlobalSignals = [ordered]@{}
foreach ($k in $SignalKeys) { $GlobalSignals[$k] = 0 }

$GlobalVerbCounts = @{}
$GlobalTemplateCounts = @{}

# Per-domain accumulator
$Domains = @{}

function Get-OrCreateDomain([string]$DomainKey, [string]$Category, [string]$Subdir) {
    if (-not $Domains.ContainsKey($DomainKey)) {
        $sigMap = [ordered]@{}
        foreach ($k in $SignalKeys) { $sigMap[$k] = 0 }
        $Domains[$DomainKey] = [ordered]@{
            domain               = $DomainKey
            category             = $Category
            subdir               = $Subdir
            totalFiles           = 0
            supportedNowCount    = 0
            pendingBindCount     = 0
            catalogUnitCount     = 0
            negativeCount        = 0
            auditFilenameCount   = 0
            auditBeginTagCount   = 0
            over40CharCount      = 0
            sceneSignalFiles     = 0
            assetSignalFiles     = 0
            signals              = $sigMap
            capTags              = @{}
            auditCapTags         = @{}
            verbPrefixes         = @{}
            structuralTemplates  = @{}
        }
    }
    return $Domains[$DomainKey]
}

foreach ($file in $AllFiles) {
    $TotalFiles++
    $content = [System.IO.File]::ReadAllText($file.FullPath)

    # Determine domain
    $parts = $file.RelPath.Split('/')
    $isTopLevel = ($parts.Length -eq 1)
    if ($isTopLevel) {
        $category = "Root"
        $subdir = "CatalogUnitFixtures"
        $domainKey = "Root/CatalogUnitFixtures"
    } elseif ($parts.Length -ge 3) {
        $category = $parts[0]
        $subdir = $parts[1]
        $domainKey = "$category/$subdir"
    } else {
        $category = $parts[0]
        $subdir = "(root)"
        $domainKey = "$category/(root)"
    }

    $dom = Get-OrCreateDomain -DomainKey $domainKey -Category $category -Subdir $subdir
    $dom.totalFiles++

    # Extract @topic tags
    $topics = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::Ordinal)
    foreach ($m in $RxTopic.Matches($content)) {
        $rawTopics = $m.Groups[1].Value.Trim()
        if ($rawTopics.EndsWith("*/")) { $rawTopics = $rawTopics.Substring(0, $rawTopics.Length - 2).Trim() }
        foreach ($part in $rawTopics.Split(',')) {
            $tok = $part.Trim()
            if ($tok.Length -gt 0) {
                [void]$topics.Add($tok)
            }
        }
    }

    $hasSupportedNow = $topics.Contains("Status:SupportedNow")
    $hasPendingBind  = $topics.Contains("Status:PendingBind")
    $hasAnyStatus    = $false
    foreach ($t in $topics) {
        if ($t.StartsWith("Status:", [System.StringComparison]::Ordinal)) {
            $hasAnyStatus = $true
            break
        }
    }

    $statusLabel = "Unclassified"
    if ($hasSupportedNow) {
        $SupportedNowCount++
        $dom.supportedNowCount++
        $statusLabel = "SupportedNow"
    } elseif ($hasPendingBind) {
        $PendingBindCount++
        $dom.pendingBindCount++
        $statusLabel = "PendingBind"
    } elseif ($isTopLevel -and (-not $hasAnyStatus)) {
        $CatalogUnitFixturesCount++
        $dom.catalogUnitCount++
        $CatalogUnitFixtureFiles.Add($file.RelPath)
        $statusLabel = "CatalogUnitFixture"
    } else {
        $UnclassifiedFiles.Add($file.RelPath)
    }

    # Check CodeModeNegative
    $isNegative = $topics.Contains("CodeModeNegative")
    if ($isNegative) {
        $dom.negativeCount++
        $NegativeFiles.Add([ordered]@{
            relPath = $file.RelPath
            domain  = $domainKey
            status  = $statusLabel
        })
    }

    # Cap:* tags and Cap:*Audit tags
    foreach ($t in $topics) {
        if ($t.StartsWith("Cap:", [System.StringComparison]::Ordinal)) {
            $AllCapTagCounts[$t] = ($AllCapTagCounts[$t] ?? 0) + 1
            $dom.capTags[$t] = ($dom.capTags[$t] ?? 0) + 1
            if ($t -match 'Audit') {
                $AuditCapTagCounts[$t] = ($AuditCapTagCounts[$t] ?? 0) + 1
                $dom.auditCapTags[$t] = ($dom.auditCapTags[$t] ?? 0) + 1
            }
        }
    }

    # Audit filename check (case-insensitive)
    if ($file.Stem.IndexOf("Audit", [System.StringComparison]::OrdinalIgnoreCase) -ge 0) {
        $AuditFilenameFiles.Add($file.RelPath)
        $dom.auditFilenameCount++
    }

    # Filename > 40 chars (excluding .as)
    if ($file.Stem.Length -gt 40) {
        $dom.over40CharCount++
        $Over40CharFiles.Add([ordered]@{
            relPath = $file.RelPath
            stem    = $file.Stem
            length  = $file.Stem.Length
            domain  = $domainKey
        })
    }

    # @begin tags containing 'audit' (case-insensitive)
    foreach ($m in $RxBegin.Matches($content)) {
        $beginTag = $m.Groups[1].Value
        if ($beginTag.IndexOf("audit", [System.StringComparison]::OrdinalIgnoreCase) -ge 0) {
            $dom.auditBeginTagCount++
            [void]$AuditBeginTagDistinct.Add($beginTag)
            $AuditBeginTags.Add([ordered]@{
                relPath = $file.RelPath
                tag     = $beginTag
                domain  = $domainKey
            })
        }
    }

    # Verb prefix extraction from filename stem
    $verbMatch = $RxFirstWord.Match($file.Stem)
    $verb = if ($verbMatch.Success) { $verbMatch.Groups[1].Value } else { "Other" }
    $GlobalVerbCounts[$verb] = ($GlobalVerbCounts[$verb] ?? 0) + 1
    $dom.verbPrefixes[$verb] = ($dom.verbPrefixes[$verb] ?? 0) + 1

    # Strip comments before scanning code body for UE API signals
    $codeBody = $RxBlockComment.Replace($content, " ")
    $codeBody = $RxLineComment.Replace($codeBody, " ")

    $matchedSignals = @{}
    foreach ($sigKey in $SignalKeys) {
        if ($SignalPatterns[$sigKey].IsMatch($codeBody)) {
            $matchedSignals[$sigKey] = $true
            $GlobalSignals[$sigKey]++
            $dom.signals[$sigKey]++
        }
    }

    # Classify scene vs asset usage for this file (used for Editor profile inference)
    $usesScene = (
        $matchedSignals.ContainsKey("GetAllActorsOfClass") -or
        $matchedSignals.ContainsKey("SpawnActor") -or
        $matchedSignals.ContainsKey("UStaticMeshComponent") -or
        $matchedSignals.ContainsKey("ULightComponent") -or
        $matchedSignals.ContainsKey("UPointLightComponent") -or
        $matchedSignals.ContainsKey("UDirectionalLightComponent") -or
        $matchedSignals.ContainsKey("USpotLightComponent") -or
        $matchedSignals.ContainsKey("ULandscape") -or
        $matchedSignals.ContainsKey("UCollision") -or
        $matchedSignals.ContainsKey("LineTraceOrSweep") -or
        $matchedSignals.ContainsKey("UNavigationSystemOrNavMesh")
    )
    $usesAsset = (
        $matchedSignals.ContainsKey("AssetRegistry") -or
        $matchedSignals.ContainsKey("GamePathFilter") -or
        $matchedSignals.ContainsKey("UDataTable") -or
        $matchedSignals.ContainsKey("UDataAsset") -or
        $matchedSignals.ContainsKey("UBlueprint") -or
        $matchedSignals.ContainsKey("UMaterialOrMID") -or
        $matchedSignals.ContainsKey("UUserWidgetOrWidget")
    )
    if ($usesScene) { $dom.sceneSignalFiles++ }
    if ($usesAsset) { $dom.assetSignalFiles++ }

    # Structural template classification
    $hasLoop = $RxLoop.IsMatch($codeBody)
    $hasMain = $RxMainFunc.IsMatch($codeBody)
    $hasEmit = $RxEmitOrLog.IsMatch($codeBody)
    $hasMod  = $matchedSignals.ContainsKey("EditorModify")
    $hasAR   = $matchedSignals.ContainsKey("AssetRegistry")
    $hasAll  = $matchedSignals.ContainsKey("GetAllActorsOfClass")
    $hasSpwn = $matchedSignals.ContainsKey("SpawnActor")

    $templateName = if ($hasAR -and $hasLoop -and $hasMod) {
        "AssetRegistryScan+Loop+Modify"
    } elseif ($hasAR -and $hasLoop) {
        "AssetRegistryScan+Loop+Report"
    } elseif ($hasAll -and $hasLoop -and $hasMod) {
        "WorldActorScan+Loop+Modify"
    } elseif ($hasAll -and $hasLoop) {
        "WorldActorScan+Loop+Report"
    } elseif ($hasSpwn -and $hasMod) {
        "SpawnActor+Modify"
    } elseif ($hasSpwn) {
        "SpawnActor+InspectOrMutate"
    } elseif ($hasMain) {
        "FullSource+MainEntrypoint"
    } elseif ($hasMod) {
        "DirectObjectMutation+Modify"
    } elseif ($hasLoop -and $hasEmit) {
        "GenericLoop+EmitOrLog"
    } else {
        "DirectStatements+EmitOrLog"
    }

    $GlobalTemplateCounts[$templateName] = ($GlobalTemplateCounts[$templateName] ?? 0) + 1
    $dom.structuralTemplates[$templateName] = ($dom.structuralTemplates[$templateName] ?? 0) + 1
}

function ConvertTo-SortedCountMap([hashtable]$Map) {
    $ordered = [ordered]@{}
    foreach ($entry in ($Map.GetEnumerator() | Sort-Object -Property @{ Expression = { $_.Value }; Descending = $true }, @{ Expression = { $_.Key }; Ascending = $true })) {
        $ordered[$entry.Key] = $entry.Value
    }
    return $ordered
}

# Finalize per-domain profiles and sorted sub-maps
$DomainList = [System.Collections.Generic.List[object]]::new()
$ProfileCounts = [ordered]@{
    SharedOnly                = 0
    EditorSceneLevel          = 0
    EditorAssetSandbox        = 0
    EditorHybridSceneAndAsset = 0
    RuntimeGameWorld          = 0
    CatalogUnitFixtures       = 0
}

foreach ($dKey in ($Domains.Keys | Sort-Object)) {
    $d = $Domains[$dKey]
    $n = [Math]::Max(1, $d.totalFiles)
    $sceneRatio = [Math]::Round($d.sceneSignalFiles / $n, 3)
    $assetRatio = [Math]::Round($d.assetSignalFiles / $n, 3)

    $profile = switch ($d.category) {
        "Shared" { "SharedOnly" }
        "Game"   { "RuntimeGameWorld" }
        "Root"   { "CatalogUnitFixtures" }
        "Editor" {
            $hasStrongScene = ($d.sceneSignalFiles -ge 3 -and $sceneRatio -ge 0.20)
            $hasStrongAsset = ($d.assetSignalFiles -ge 3 -and $assetRatio -ge 0.20)
            if ($hasStrongScene -and $hasStrongAsset) {
                "EditorHybridSceneAndAsset"
            } elseif ($d.assetSignalFiles -gt $d.sceneSignalFiles) {
                "EditorAssetSandbox"
            } else {
                "EditorSceneLevel"
            }
        }
        default { "SharedOnly" }
    }
    $ProfileCounts[$profile] = ($ProfileCounts[$profile] ?? 0) + 1

    # Non-zero signals sorted by frequency
    $nonZeroSignals = [ordered]@{}
    foreach ($sKey in ($SignalKeys | Where-Object { $d.signals[$_] -gt 0 } | Sort-Object -Property @{ Expression = { $d.signals[$_] }; Descending = $true }, @{ Expression = { $_ }; Ascending = $true })) {
        $nonZeroSignals[$sKey] = $d.signals[$sKey]
    }

    $DomainList.Add([ordered]@{
        domain               = $d.domain
        category             = $d.category
        subdir               = $d.subdir
        fixtureProfile       = $profile
        totalFiles           = $d.totalFiles
        supportedNowCount    = $d.supportedNowCount
        pendingBindCount     = $d.pendingBindCount
        catalogUnitCount     = $d.catalogUnitCount
        negativeCount        = $d.negativeCount
        auditFilenameCount   = $d.auditFilenameCount
        auditBeginTagCount   = $d.auditBeginTagCount
        over40CharCount      = $d.over40CharCount
        sceneSignalFiles     = $d.sceneSignalFiles
        assetSignalFiles     = $d.assetSignalFiles
        sceneSignalRatio     = $sceneRatio
        assetSignalRatio     = $assetRatio
        signals              = $nonZeroSignals
        capTags              = ConvertTo-SortedCountMap $d.capTags
        auditCapTags         = ConvertTo-SortedCountMap $d.auditCapTags
        verbPrefixes         = ConvertTo-SortedCountMap $d.verbPrefixes
        structuralTemplates  = ConvertTo-SortedCountMap $d.structuralTemplates
    })
}

$SortedAuditCapTags    = ConvertTo-SortedCountMap $AuditCapTagCounts
$SortedAllCapTags      = ConvertTo-SortedCountMap $AllCapTagCounts
$SortedGlobalVerbs     = ConvertTo-SortedCountMap $GlobalVerbCounts
$SortedGlobalTemplates = ConvertTo-SortedCountMap $GlobalTemplateCounts

$AuditCapTagDistinctCount = $AuditCapTagCounts.Count
$AuditCapTagTotalOccurrences = 0
foreach ($v in $AuditCapTagCounts.Values) { $AuditCapTagTotalOccurrences += $v }

$SortedOver40 = @($Over40CharFiles | Sort-Object -Property @{ Expression = { $_.length }; Descending = $true }, @{ Expression = { $_.relPath }; Ascending = $true })
$MaxStemLength = if ($SortedOver40.Count -gt 0) { $SortedOver40[0].length } else { 0 }

$Stopwatch.Stop()

# Build fixture_requirements.json payload
$SurveyReport = [ordered]@{
    schemaVersion            = 1
    corpusRoot               = $CorpusRoot.Replace('\', '/')
    scanDurationMs           = [Math]::Round($Stopwatch.Elapsed.TotalMilliseconds, 1)
    totalFiles               = $TotalFiles
    supportedNowCount        = $SupportedNowCount
    pendingBindCount         = $PendingBindCount
    catalogUnitFixturesCount = $CatalogUnitFixturesCount
    unclassifiedCount        = $UnclassifiedFiles.Count
    negativeCount            = $NegativeFiles.Count
    profileDomainCounts      = $ProfileCounts
    globalSignals            = $GlobalSignals
    namingAndHomogenization  = [ordered]@{
        auditFilenameCount          = $AuditFilenameFiles.Count
        auditBeginTagCount          = $AuditBeginTags.Count
        auditBeginTagDistinctCount  = $AuditBeginTagDistinct.Count
        auditCapTagCount            = $AuditCapTagDistinctCount
        auditCapTagTotalOccurrences = $AuditCapTagTotalOccurrences
        auditCapTags                = $SortedAuditCapTags
        over40CharCount             = $Over40CharFiles.Count
        maxFilenameStemLength       = $MaxStemLength
        verbPrefixDistribution      = $SortedGlobalVerbs
        structuralTemplateClusters  = $SortedGlobalTemplates
        topLongestFilenames         = @($SortedOver40 | Select-Object -First 30)
        auditFilenames              = @($AuditFilenameFiles)
        auditBeginTags              = @($AuditBeginTags)
        over40CharFilenames         = @($SortedOver40 | ForEach-Object { $_.relPath })
    }
    catalogUnitFixtures      = @($CatalogUnitFixtureFiles)
    negativeFiles            = @($NegativeFiles)
    unclassifiedFiles        = @($UnclassifiedFiles)
    allCapTags               = $SortedAllCapTags
    domains                  = @($DomainList)
}

$JsonPath = Join-Path $OutDir "fixture_requirements.json"
$MdPath   = Join-Path $OutDir "fixture_requirements.md"
$ProofPath = Join-Path $OutDir "task-1.3-cases.json"

$SurveyReport | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $JsonPath -Encoding utf8

# Build fixture_requirements.md summary
$md = [System.Text.StringBuilder]::new()
[void]$md.AppendLine("# CodeMode Corpus Fixture Requirements & Homogenization Survey")
[void]$md.AppendLine("")
[void]$md.AppendLine("- **Corpus Root**: ``$($SurveyReport.corpusRoot)``")
[void]$md.AppendLine("- **Total Files Scanned**: **$TotalFiles** (in $($SurveyReport.scanDurationMs) ms)")
[void]$md.AppendLine("- **Status Split**:")
[void]$md.AppendLine("  - ``Status:SupportedNow``: **$SupportedNowCount**")
[void]$md.AppendLine("  - ``Status:PendingBind``: **$PendingBindCount**")
[void]$md.AppendLine("  - ``CatalogUnitFixtures`` (protected top-level ``Authored/CodeMode/*.as``): **$CatalogUnitFixturesCount**")
[void]$md.AppendLine("  - Unclassified: **$($UnclassifiedFiles.Count)**")
[void]$md.AppendLine("- **Negative Corpus (``@topic CodeModeNegative``)**: **$($NegativeFiles.Count)**")
[void]$md.AppendLine("")
[void]$md.AppendLine("## 1. Fixture Profile Distribution Across Domains")
[void]$md.AppendLine("")
[void]$md.AppendLine("| Fixture Profile | Domain Count |")
[void]$md.AppendLine("| --- | ---: |")
foreach ($pk in $ProfileCounts.Keys) {
    [void]$md.AppendLine("| ``$pk`` | $($ProfileCounts[$pk]) |")
}
[void]$md.AppendLine("")
[void]$md.AppendLine("## 2. Global UE API & Fixture Signal Usage")
[void]$md.AppendLine("")
[void]$md.AppendLine("| Signal | Files Matching | % of Total |")
[void]$md.AppendLine("| --- | ---: | ---: |")
foreach ($entry in ($GlobalSignals.GetEnumerator() | Sort-Object -Property @{ Expression = { $_.Value }; Descending = $true }, @{ Expression = { $_.Key }; Ascending = $true })) {
    $pct = [Math]::Round(($entry.Value * 100.0) / [Math]::Max(1, $TotalFiles), 1)
    [void]$md.AppendLine("| ``$($entry.Key)`` | $($entry.Value) | $pct% |")
}
[void]$md.AppendLine("")
[void]$md.AppendLine("## 3. Per-Domain Breakdown")
[void]$md.AppendLine("")
[void]$md.AppendLine("| Domain | Profile | Total | SupportedNow | PendingBind | Negative | Audit* Files | >40 Chars | Top UE API Signals |")
[void]$md.AppendLine("| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |")
foreach ($d in $DomainList) {
    $topSigs = @($d.signals.GetEnumerator() | Select-Object -First 4 | ForEach-Object { "$($_.Key)($($_.Value))" }) -join ", "
    if ([string]::IsNullOrEmpty($topSigs)) { $topSigs = "-" }
    [void]$md.AppendLine("| ``$($d.domain)`` | ``$($d.fixtureProfile)`` | $($d.totalFiles) | $($d.supportedNowCount) | $($d.pendingBindCount) | $($d.negativeCount) | $($d.auditFilenameCount) | $($d.over40CharCount) | $topSigs |")
}
[void]$md.AppendLine("")
[void]$md.AppendLine("## 4. Non-UE Naming & Homogenization Inventory")
[void]$md.AppendLine("")
[void]$md.AppendLine("- **Filenames containing ``Audit`` (case-insensitive)**: **$($AuditFilenameFiles.Count)**")
[void]$md.AppendLine("- **``@begin`` tags containing ``audit``**: **$($AuditBeginTags.Count)** (distinct: $($AuditBeginTagDistinct.Count))")
[void]$md.AppendLine("- **Distinct ``@topic Cap:*Audit`` tags**: **$AuditCapTagDistinctCount** (total tag occurrences: $AuditCapTagTotalOccurrences)")
[void]$md.AppendLine("- **Filenames > 40 chars (excluding ``.as``)**: **$($Over40CharFiles.Count)** (max length: $MaxStemLength)")
[void]$md.AppendLine("")
[void]$md.AppendLine("### 4.1 ``@topic Cap:*Audit`` Tags")
[void]$md.AppendLine("")
[void]$md.AppendLine("| Cap Tag | File Count |")
[void]$md.AppendLine("| --- | ---: |")
foreach ($kv in $SortedAuditCapTags.GetEnumerator()) {
    [void]$md.AppendLine("| ``$($kv.Key)`` | $($kv.Value) |")
}
[void]$md.AppendLine("")
[void]$md.AppendLine("### 4.2 Top Verb Prefixes (Homogenization)")
[void]$md.AppendLine("")
[void]$md.AppendLine("| Verb Prefix | File Count | % of Total |")
[void]$md.AppendLine("| --- | ---: | ---: |")
foreach ($kv in ($SortedGlobalVerbs.GetEnumerator() | Select-Object -First 25)) {
    $pct = [Math]::Round(($kv.Value * 100.0) / [Math]::Max(1, $TotalFiles), 1)
    [void]$md.AppendLine("| ``$($kv.Key)`` | $($kv.Value) | $pct% |")
}
[void]$md.AppendLine("")
[void]$md.AppendLine("### 4.3 Structural Template Clusters")
[void]$md.AppendLine("")
[void]$md.AppendLine("| Template Pattern | File Count | % of Total |")
[void]$md.AppendLine("| --- | ---: | ---: |")
foreach ($kv in $SortedGlobalTemplates.GetEnumerator()) {
    $pct = [Math]::Round(($kv.Value * 100.0) / [Math]::Max(1, $TotalFiles), 1)
    [void]$md.AppendLine("| ``$($kv.Key)`` | $($kv.Value) | $pct% |")
}
[void]$md.AppendLine("")
[void]$md.AppendLine("### 4.4 Longest Filenames (Top 15)")
[void]$md.AppendLine("")
[void]$md.AppendLine("| Length | Relative Path |")
[void]$md.AppendLine("| ---: | --- |")
foreach ($item in ($SortedOver40 | Select-Object -First 15)) {
    [void]$md.AppendLine("| $($item.length) | ``$($item.relPath)`` |")
}
[void]$md.AppendLine("")
[void]$md.AppendLine("## 5. Protected CatalogUnitFixtures ($CatalogUnitFixturesCount)")
[void]$md.AppendLine("")
foreach ($cf in $CatalogUnitFixtureFiles) {
    [void]$md.AppendLine("- ``$cf``")
}
[void]$md.AppendLine("")
[void]$md.AppendLine("## 6. Negative Corpus Files ($($NegativeFiles.Count))")
[void]$md.AppendLine("")
[void]$md.AppendLine("| Relative Path | Domain | Status |")
[void]$md.AppendLine("| --- | --- | --- |")
foreach ($nf in $NegativeFiles) {
    [void]$md.AppendLine("| ``$($nf.relPath)`` | ``$($nf.domain)`` | ``$($nf.status)`` |")
}

Set-Content -LiteralPath $MdPath -Value $md.ToString() -Encoding utf8

# Build task-1.3-cases.json proof report
$AccountedTotal = $SupportedNowCount + $PendingBindCount + $CatalogUnitFixturesCount
$SurveyPassed = (
    ($TotalFiles -ge 2352) -and
    ($UnclassifiedFiles.Count -eq 0) -and
    ($AccountedTotal -eq $TotalFiles)
)

$ProofReport = [ordered]@{
    task                     = "1.3"
    passed                   = $SurveyPassed
    totalFiles               = $TotalFiles
    supportedNowCount        = $SupportedNowCount
    pendingBindCount         = $PendingBindCount
    catalogUnitFixturesCount = $CatalogUnitFixturesCount
    unclassifiedCount        = $UnclassifiedFiles.Count
    negativeCount            = $NegativeFiles.Count
    auditFilenameCount       = $AuditFilenameFiles.Count
    auditBeginTagCount       = $AuditBeginTags.Count
    auditCapTagCount         = $AuditCapTagDistinctCount
    auditCapTagOccurrences   = $AuditCapTagTotalOccurrences
    over40CharCount          = $Over40CharFiles.Count
    domainCount              = $DomainList.Count
    scanDurationMs           = $SurveyReport.scanDurationMs
    cases                    = @(
        [ordered]@{
            name    = "Static fixture survey covers 100% of on-disk Authored/CodeMode files (2352 total = 883 SupportedNow + 1457 PendingBind + 12 CatalogUnitFixtures)"
            passed  = $SurveyPassed
            details = "totalFiles=$TotalFiles, supportedNow=$SupportedNowCount, pendingBind=$PendingBindCount, catalogUnitFixtures=$CatalogUnitFixturesCount, unclassified=$($UnclassifiedFiles.Count), negative=$($NegativeFiles.Count)"
        }
    )
    outputs                  = [ordered]@{
        fixtureRequirementsJson = $JsonPath.Replace('\', '/')
        fixtureRequirementsMd   = $MdPath.Replace('\', '/')
        taskProofJson           = $ProofPath.Replace('\', '/')
    }
}

$ProofReport | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $ProofPath -Encoding utf8

Write-Output "Survey complete in $($SurveyReport.scanDurationMs) ms: totalFiles=$TotalFiles (SupportedNow=$SupportedNowCount, PendingBind=$PendingBindCount, CatalogUnitFixtures=$CatalogUnitFixturesCount, Unclassified=$($UnclassifiedFiles.Count), Negative=$($NegativeFiles.Count))"
Write-Output "Naming inventory: AuditFilenames=$($AuditFilenameFiles.Count), AuditBeginTags=$($AuditBeginTags.Count), AuditCapTags=$AuditCapTagDistinctCount ($AuditCapTagTotalOccurrences occurrences), Over40Chars=$($Over40CharFiles.Count)"
Write-Output "Outputs written to: $OutDir"

if (-not $SurveyPassed) {
    Write-Error "Survey validation failed: totalFiles=$TotalFiles, unclassified=$($UnclassifiedFiles.Count)"
    exit 1
}
exit 0
