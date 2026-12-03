[CmdletBinding()]
param(
	[string]$Configuration = "Development",
	[switch]$Build
)

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$ToolRoot = Resolve-Path (Join-Path $ScriptDir "..")
$PluginRoot = Resolve-Path (Join-Path $ToolRoot "..\..")
$ProjectDir = Resolve-Path (Join-Path $PluginRoot "..\..")
$WorkspaceRoot = Resolve-Path (Join-Path $ProjectDir "..")

$Suffix = if ($Configuration -eq "Development") { "" } else { "-Win64-$Configuration" }
$CliExe = Join-Path $ProjectDir "Binaries\Win64\AngelscriptCLI$Suffix.exe"
$ToolDll = Join-Path $ProjectDir "Binaries\Win64\AngelscriptTool$Suffix.dll"
$GameTestsExe = Join-Path $ProjectDir "Binaries\Win64\AngelscriptGameTests\AngelscriptGameTests$Suffix.exe"

if ($Build)
{
	& (Join-Path $ToolRoot "BuildAngelscriptTool.ps1") -Configuration $Configuration -Target All
	if ($LASTEXITCODE -ne 0) { throw "BuildAngelscriptTool.ps1 failed" }
}

if (-not (Test-Path $CliExe)) { throw "AngelscriptCLI not found: $CliExe" }
if (-not (Test-Path $ToolDll)) { throw "AngelscriptTool DLL not found: $ToolDll" }
if (-not (Test-Path $GameTestsExe)) { throw "AngelscriptGameTests not found: $GameTestsExe" }

$RunId = [Guid]::NewGuid().ToString("N").Substring(0, 10)
$FixtureRoot = Join-Path $WorkspaceRoot "Saved\AgentTemp\angelscript-tool-e2e\$RunId"
New-Item -ItemType Directory -Force -Path $FixtureRoot | Out-Null

$Passed = 0
function Assert-True([bool]$Condition, [string]$Message)
{
	if (-not $Condition)
	{
		throw "ASSERTION FAILED: $Message"
	}
	$script:Passed++
	Write-Host "  [PASS] $Message" -ForegroundColor Green
}

try
{
	Write-Host "[AngelscriptToolE2E] 1. Exporting real UE ModuleCache.aspack via AngelscriptGameTests..."
	$env:AS_TOOL_EXPORT_FIXTURE_ROOT = $FixtureRoot
	try
	{
		& $GameTestsExe "AngelscriptBind.Game.ModuleCache.ExportToolFixturePack" --verbosity quiet
		if ($LASTEXITCODE -ne 0)
		{
			throw "AngelscriptGameTests fixture export failed with exit code $LASTEXITCODE"
		}
	}
	finally
	{
		Remove-Item Env:AS_TOOL_EXPORT_FIXTURE_ROOT -ErrorAction SilentlyContinue
	}

	$PackFile = Get-ChildItem -Path (Join-Path $FixtureRoot "Saved\AngelscriptCache") -Recurse -Filter "ModuleCache.aspack" |
		Select-Object -First 1 -ExpandProperty FullName
	Assert-True (-not [string]::IsNullOrWhiteSpace($PackFile) -and (Test-Path $PackFile)) "Real UE ModuleCache.aspack exported ($PackFile)"

	$ScriptRoot = Join-Path $FixtureRoot "Script"
	$ValidFile = Join-Path $ScriptRoot "ToolValidActor.as"
	$InvalidFile = Join-Path $ScriptRoot "ToolInvalidActor.as"

	@"
class AToolValidActor : ASharedBaseActor
{
	UPROPERTY()
	FVector Offset = FVector(1.0, 2.0, 3.0);

	UPROPERTY()
	TArray<int> Scores;

	UFUNCTION()
	int ComputeTotal()
	{
		int Total = SharedLib::AddNumbers(GetBaseScore(), Scores.Num());
		for (auto Val : Scores)
		{
			Total += Val;
		}
		for (int Val2 : Scores)
		{
			Total += Val2;
		}
		return Total;
	}
}
"@ | Set-Content -Path $ValidFile -Encoding UTF8

	@"
class AToolInvalidActor : AActor
{
	UFUNCTION()
	void BrokenMethod()
	{
		FVector V = FVector(1.0, 2.0, 3.0);
		int Bad = V.NonExistentMethodOnVector();
	}
}
"@ | Set-Content -Path $InvalidFile -Encoding UTF8

	Write-Host "[AngelscriptToolE2E] 2. Testing AngelscriptCLI.exe..."

	# 2a. Explicit --host + valid file (reusing cached SharedLib module)
	$OutValid = (& $CliExe check --host $PackFile --script-root $ScriptRoot --format json $ValidFile) -join "`n"
	$CodeValid = $LASTEXITCODE
	if ($CodeValid -ne 0) { Write-Host "  [DEBUG] OutValid: $OutValid" -ForegroundColor Yellow }
	$JsonValid = $OutValid | ConvertFrom-Json
	Assert-True ($CodeValid -eq 0) "CLI valid check exit code == 0 (actual: $CodeValid)"
	Assert-True ($JsonValid.ok -eq $true) "CLI valid check JSON ok == true"
	Assert-True ($JsonValid.errorCount -eq 0) "CLI valid check errorCount == 0"
	Assert-True ($JsonValid.cachedModulesReused -ge 1) "CLI valid check reused cached SharedLib module (reused=$($JsonValid.cachedModulesReused))"

	# 2b. Auto-discovery (NO --host, only --script-root)
	$OutAuto = (& $CliExe check --script-root $ScriptRoot --format json $ValidFile) -join "`n"
	$CodeAuto = $LASTEXITCODE
	$JsonAuto = $OutAuto | ConvertFrom-Json
	Assert-True ($CodeAuto -eq 0 -and $JsonAuto.ok -eq $true) "CLI auto-discovered ModuleCache.aspack from --script-root and passed"

	# 2c. Invalid file -> exit code 1 with structured ASxxxx diagnostic
	$OutInvalid = (& $CliExe check --host $PackFile --script-root $ScriptRoot --format json $InvalidFile) -join "`n"
	$CodeInvalid = $LASTEXITCODE
	$JsonInvalid = $OutInvalid | ConvertFrom-Json
	Assert-True ($CodeInvalid -eq 1) "CLI invalid check exit code == 1 (actual: $CodeInvalid)"
	Assert-True ($JsonInvalid.ok -eq $false -and $JsonInvalid.errorCount -ge 1) "CLI invalid check reported errorCount >= 1 (actual: $($JsonInvalid.errorCount))"
	Assert-True ($JsonInvalid.diagnostics.Count -ge 1 -and $JsonInvalid.diagnostics[0].line -ge 1 -and $JsonInvalid.diagnostics[0].code -match "^AS\d+") "CLI invalid diagnostic has line & ASxxxx code ($($JsonInvalid.diagnostics[0].code) at line $($JsonInvalid.diagnostics[0].line))"

	# 2d. Missing / corrupt --host -> exit code 2
	$OutMissing = (& $CliExe check --host (Join-Path $FixtureRoot "DoesNotExist.aspack") --format json $ValidFile) -join "`n"
	$CodeMissing = $LASTEXITCODE
	$JsonMissing = $OutMissing | ConvertFrom-Json
	Assert-True ($CodeMissing -eq 2 -and $JsonMissing.infrastructureError -eq $true) "CLI missing --host exit code == 2 and infrastructureError == true"

	# 2e. inspect FVector and AActor
	$OutVec = (& $CliExe inspect FVector --host $PackFile --format json) -join "`n"
	$CodeVec = $LASTEXITCODE
	$JsonVec = $OutVec | ConvertFrom-Json
	Assert-True ($CodeVec -eq 0 -and $JsonVec.found -eq $true -and $JsonVec.properties.Count -ge 3) "CLI inspect FVector found with properties (count=$($JsonVec.properties.Count))"

	$OutActor = (& $CliExe inspect AActor --host $PackFile --format json) -join "`n"
	$CodeActor = $LASTEXITCODE
	$JsonActor = $OutActor | ConvertFrom-Json
	Assert-True ($CodeActor -eq 0 -and $JsonActor.found -eq $true -and $JsonActor.methods.Count -ge 1) "CLI inspect AActor found with methods (count=$($JsonActor.methods.Count))"

	# 2f. symbols --filter "FVector*"
	$OutSyms = (& $CliExe symbols --host $PackFile --filter "FVector*" --format json) -join "`n"
	$CodeSyms = $LASTEXITCODE
	$JsonSyms = $OutSyms | ConvertFrom-Json
	Assert-True ($CodeSyms -eq 0 -and $JsonSyms.count -ge 1) "CLI symbols --filter 'FVector*' returned count=$($JsonSyms.count)"

	# 2g. --format text outputs (check valid/invalid, inspect, symbols)
	$OutTextValid = (& $CliExe check --host $PackFile --script-root $ScriptRoot --format text $ValidFile) -join "`n"
	$CodeTextValid = $LASTEXITCODE
	Assert-True ($CodeTextValid -eq 0 -and $OutTextValid -match "^OK:") "CLI check --format text valid passed ($($OutTextValid.Trim()))"

	$OutTextInvalid = (& $CliExe check --host $PackFile --script-root $ScriptRoot --format text $InvalidFile) -join "`n"
	$CodeTextInvalid = $LASTEXITCODE
	Assert-True ($CodeTextInvalid -eq 1 -and $OutTextInvalid -match "error" -and $OutTextInvalid -match "NonExistentMethodOnVector") "CLI check --format text invalid renders Clang-style diagnostic"

	$OutTextInspect = (& $CliExe inspect FVector --host $PackFile --format text) -join "`n"
	$CodeTextInspect = $LASTEXITCODE
	Assert-True ($CodeTextInspect -eq 0 -and $OutTextInspect -match "FVector") "CLI inspect --format text renders FVector summary"

	$OutTextSyms = (& $CliExe symbols --host $PackFile --filter "FVector*" --max-results 10 --format text) -join "`n"
	$CodeTextSyms = $LASTEXITCODE
	Assert-True ($CodeTextSyms -eq 0 -and $OutTextSyms -match "FVector") "CLI symbols --format text lists FVector symbols"

	# 2h. Full-directory check (no positional file args)
	$FullDirRoot = Join-Path $FixtureRoot "FullDirScript"
	New-Item -ItemType Directory -Force -Path $FullDirRoot | Out-Null
	Copy-Item (Join-Path $ScriptRoot "SharedLib.as") (Join-Path $FullDirRoot "SharedLib.as")
	Copy-Item $ValidFile (Join-Path $FullDirRoot "ToolValidActor.as")
	$OutFullDir = (& $CliExe check --cache $PackFile --script-root $FullDirRoot --format json) -join "`n"
	$CodeFullDir = $LASTEXITCODE
	$JsonFullDir = $OutFullDir | ConvertFrom-Json
	Assert-True ($CodeFullDir -eq 0 -and $JsonFullDir.ok -eq $true -and $JsonFullDir.filesChecked -eq 2) "CLI full-directory check (--cache alias, no file args) checked $($JsonFullDir.filesChecked) files"

	# 2i. Corrupt / tampered ModuleCache.aspack -> exit code 2
	$CorruptPack = Join-Path $FixtureRoot "Corrupt.aspack"
	$PackBytes = [System.IO.File]::ReadAllBytes($PackFile)
	$PackBytes[$PackBytes.Length - 60] = $PackBytes[$PackBytes.Length - 60] -bxor 0xFF
	[System.IO.File]::WriteAllBytes($CorruptPack, $PackBytes)
	$OutCorrupt = (& $CliExe check --host $CorruptPack --script-root $ScriptRoot --format json $ValidFile) -join "`n"
	$CodeCorrupt = $LASTEXITCODE
	$JsonCorrupt = $OutCorrupt | ConvertFrom-Json
	Assert-True ($CodeCorrupt -eq 2 -and $JsonCorrupt.infrastructureError -eq $true) "CLI tampered ModuleCache.aspack rejected with exit code 2 (Blake3 check)"

	# 2j. Preprocessor -D define + --no-static-checks
	$DefineFile = Join-Path $ScriptRoot "ToolDefineCheck.as"
	@"
class AToolDefineActor : AActor
{
	UFUNCTION()
	int GetFlagValue() const
	{
#if TOOL_CUSTOM_DEFINE
		return 1;
#else
		return UndefinedSymbolWhenFlagMissing;
#endif
	}
}
"@ | Set-Content -Path $DefineFile -Encoding UTF8
	$OutNoDef = (& $CliExe check --host $PackFile --script-root $ScriptRoot --format json $DefineFile) -join "`n"
	$CodeNoDef = $LASTEXITCODE
	Assert-True ($CodeNoDef -eq 1) "CLI preprocessor guard fails without -D TOOL_CUSTOM_DEFINE (exit=$CodeNoDef)"

	$OutWithDef = (& $CliExe check --host $PackFile --script-root $ScriptRoot -D TOOL_CUSTOM_DEFINE --no-static-checks --format json $DefineFile) -join "`n"
	$CodeWithDef = $LASTEXITCODE
	$JsonWithDef = $OutWithDef | ConvertFrom-Json
	Assert-True ($CodeWithDef -eq 0 -and $JsonWithDef.ok -eq $true) "CLI passes with -D TOOL_CUSTOM_DEFINE and --no-static-checks"

	# 2k. inspect edge cases: not found, cached script class, cached script function, UE enum
	$OutNotFound = (& $CliExe inspect NoSuchSymbolXYZ123 --host $PackFile --format json) -join "`n"
	$CodeNotFound = $LASTEXITCODE
	$JsonNotFound = $OutNotFound | ConvertFrom-Json
	Assert-True ($CodeNotFound -eq 1 -and $JsonNotFound.found -eq $false) "CLI inspect unknown symbol exits 1 with found == false"

	$OutScriptClass = (& $CliExe inspect ASharedBaseActor --host $PackFile --format json) -join "`n"
	$CodeScriptClass = $LASTEXITCODE
	$JsonScriptClass = $OutScriptClass | ConvertFrom-Json
	Assert-True ($CodeScriptClass -eq 0 -and $JsonScriptClass.found -eq $true -and $JsonScriptClass.baseType -eq "AActor") "CLI inspect cached script class ASharedBaseActor (base=$($JsonScriptClass.baseType))"

	$OutScriptFn = (& $CliExe inspect "SharedLib::AddNumbers" --host $PackFile --format json) -join "`n"
	$CodeScriptFn = $LASTEXITCODE
	$JsonScriptFn = $OutScriptFn | ConvertFrom-Json
	Assert-True ($CodeScriptFn -eq 0 -and $JsonScriptFn.found -eq $true -and $JsonScriptFn.kind -eq "function") "CLI inspect cached script function SharedLib::AddNumbers"

	$OutEnum = (& $CliExe inspect ECollisionChannel --host $PackFile --format json) -join "`n"
	$CodeEnum = $LASTEXITCODE
	$JsonEnum = $OutEnum | ConvertFrom-Json
	Assert-True ($CodeEnum -eq 0 -and $JsonEnum.found -eq $true -and $JsonEnum.kind -eq "enum" -and $JsonEnum.enumValues.Count -ge 1) "CLI inspect UE enum ECollisionChannel (values=$($JsonEnum.enumValues.Count))"

	# 2l. Unknown option & unknown command -> exit code 2
	$null = & $CliExe check --unknown-flag --format json 2>$null
	Assert-True ($LASTEXITCODE -eq 2) "CLI unknown option exits with code 2"
	$null = & $CliExe boguscmd --format json 2>$null
	Assert-True ($LASTEXITCODE -eq 2) "CLI unknown command exits with code 2"

	Write-Host "[AngelscriptToolE2E] 3. Testing Python ctypes binding against AngelscriptTool.dll..."
	$PyBindingDir = Join-Path $ToolRoot "Bindings\python"
	$PyScript = @"
import sys, json
sys.path.insert(0, r'$PyBindingDir')
from angelscript_tool import AngelscriptTool

with AngelscriptTool(host_or_pack_path=r'$PackFile', script_root=r'$ScriptRoot', dll_path=r'$ToolDll') as tool:
    r_valid = tool.check([r'$ValidFile'])
    assert r_valid['ok'] is True, f'Expected ok=True: {r_valid}'
    assert r_valid['cachedModulesReused'] >= 1, f'Expected cachedModulesReused>=1: {r_valid}'

    r_invalid = tool.check([r'$InvalidFile'])
    assert r_invalid['ok'] is False and r_invalid['errorCount'] >= 1, f'Expected error: {r_invalid}'

    r_vec = tool.inspect('FVector')
    assert r_vec['found'] is True and len(r_vec['properties']) >= 3, f'Expected FVector: {r_vec}'

    r_actor = tool.inspect('AActor')
    assert r_actor['found'] is True and len(r_actor['methods']) >= 1, f'Expected AActor: {r_actor}'

    r_syms = tool.symbols('FVector*', 50)
    assert r_syms['count'] >= 1, f'Expected FVector* symbols: {r_syms}'

print(json.dumps({
    'validElapsedMs': r_valid['elapsedMs'],
    'invalidErrors': r_invalid['errorCount'],
    'vecProps': len(r_vec['properties']),
    'actorMethods': len(r_actor['methods']),
    'vecSymbols': r_syms['count'],
}))
"@
	$PyOut = $PyScript | & python -
	if ($LASTEXITCODE -ne 0) { throw "Python ctypes test failed (exit $LASTEXITCODE): $PyOut" }
	Assert-True ($LASTEXITCODE -eq 0) "Python ctypes resident AngelscriptTool.dll session passed ($PyOut)"

	Write-Host "[AngelscriptToolE2E] 4. Testing Node.js binding..."
	$NodeBindingPath = (Join-Path $ToolRoot "Bindings\nodejs\angelscript_tool.mjs") -replace "\\", "/"
	$PackFileJs = $PackFile -replace "\\", "/"
	$ScriptRootJs = $ScriptRoot -replace "\\", "/"
	$CliExeJs = $CliExe -replace "\\", "/"
	$ValidFileJs = $ValidFile -replace "\\", "/"
	$InvalidFileJs = $InvalidFile -replace "\\", "/"
	$NodeScript = @"
import { pathToFileURL } from 'node:url';
const mod = await import(pathToFileURL('$NodeBindingPath').href);
const tool = new mod.AngelscriptTool({
    hostOrPackPath: '$PackFileJs',
    scriptRoot: '$ScriptRootJs',
    cliPath: '$CliExeJs',
});
const v = tool.check(['$ValidFileJs']);
if (v.exitCode !== 0 || !v.data.ok) throw new Error('Node valid check failed: ' + JSON.stringify(v));
const inv = tool.check(['$InvalidFileJs']);
if (inv.exitCode !== 1 || inv.data.ok || inv.data.errorCount < 1) throw new Error('Node invalid check failed: ' + JSON.stringify(inv));
const vec = tool.inspect('FVector');
if (vec.exitCode !== 0 || !vec.data.found) throw new Error('Node inspect FVector failed: ' + JSON.stringify(vec));
const syms = tool.symbols({ filter: 'FVector*', maxResults: 50 });
if (syms.exitCode !== 0 || syms.data.count < 1) throw new Error('Node symbols failed: ' + JSON.stringify(syms));
console.log(JSON.stringify({ validMs: v.data.elapsedMs, invalidErrors: inv.data.errorCount, vecProps: vec.data.properties.length, syms: syms.data.count }));
"@
	$NodeOut = $NodeScript | & node --input-type=module
	if ($LASTEXITCODE -ne 0) { throw "Node.js test failed (exit $LASTEXITCODE): $NodeOut" }
	Assert-True ($LASTEXITCODE -eq 0) "Node.js wrapper passed ($NodeOut)"

	Write-Host "[AngelscriptToolE2E] ALL $Passed CHECKS PASSED!" -ForegroundColor Green
}
finally
{
	if (Test-Path $FixtureRoot)
	{
		Remove-Item -Path $FixtureRoot -Recurse -Force -ErrorAction SilentlyContinue
	}
}
