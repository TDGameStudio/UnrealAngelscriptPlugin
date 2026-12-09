[CmdletBinding()]
param(
    [string]$ScriptDir = "",
    [string]$Filter = "",
    [switch]$List,
    [switch]$StopOnFirstFailure,
    [string]$Report = "",
    [int]$DebugPort = 0,
    [switch]$WaitForDebugger,
    [double]$WaitForDebuggerTimeoutSeconds = 60.0
)

$ErrorActionPreference = "Stop"

$PluginRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$ProjectRoot = (Resolve-Path (Join-Path $PluginRoot "..\..")).Path
$WorkspaceRoot = (Resolve-Path (Join-Path $ProjectRoot "..")).Path

$ExeCandidates = @(
    (Join-Path $ProjectRoot "Binaries\Win64\AngelscriptGameTests\AngelscriptGameTests.exe"),
    (Join-Path $ProjectRoot "Binaries\Win64\AngelscriptGameTests.exe")
)
$ExePath = $ExeCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
if ([string]::IsNullOrWhiteSpace($ExePath)) {
    throw "AngelscriptGameTests.exe not found in '$($ExeCandidates -join "', '")'. Build AngelscriptGameTests first."
}

if ([string]::IsNullOrWhiteSpace($ScriptDir)) {
    $ScriptDir = Join-Path $PluginRoot "Tests\TestCode\TestSuite\Game"
} else {
    if (-not [System.IO.Path]::IsPathRooted($ScriptDir)) {
        $Candidate = Join-Path $WorkspaceRoot $ScriptDir
        if (Test-Path $Candidate) {
            $ScriptDir = (Resolve-Path $Candidate).Path
        } else {
            $ScriptDir = (Resolve-Path $ScriptDir).Path
        }
    }
}

if (-not (Test-Path $ScriptDir)) {
    throw "ScriptDir does not exist: $ScriptDir"
}

$UsingTempReport = $false
$ResolvedReport = ""
if (-not [string]::IsNullOrWhiteSpace($Report)) {
    if ([System.IO.Path]::IsPathRooted($Report)) {
        $ResolvedReport = $Report
    } else {
        $ResolvedReport = Join-Path $WorkspaceRoot $Report
    }
} else {
    $UsingTempReport = $true
    $ResolvedReport = Join-Path ([System.IO.Path]::GetTempPath()) ("as-script-tests-" + [System.Guid]::NewGuid().ToString("N") + ".json")
}

if (Test-Path $ResolvedReport) {
    Remove-Item $ResolvedReport -Force -ErrorAction SilentlyContinue
}

if ($WaitForDebugger -and $DebugPort -le 0) {
    $DebugPort = 27099
}

$env:AS_SCRIPT_TEST_DIR = $ScriptDir
$env:AS_SCRIPT_TEST_FILTER = $Filter
$env:AS_SCRIPT_TEST_LIST = if ($List) { "1" } else { "0" }
$env:AS_SCRIPT_TEST_STOP_ON_FAIL = if ($StopOnFirstFailure) { "1" } else { "0" }
$env:AS_SCRIPT_TEST_REPORT = $ResolvedReport
$env:AS_SCRIPT_TEST_DEBUG_PORT = if ($DebugPort -gt 0) { [string]$DebugPort } else { "" }
$env:AS_SCRIPT_TEST_WAIT_FOR_DEBUGGER = if ($WaitForDebugger) { "1" } else { "0" }
$env:AS_SCRIPT_TEST_WAIT_TIMEOUT = [string]$WaitForDebuggerTimeoutSeconds

try {
    & $ExePath "[ScriptSuite][CLI]"
    $ExitCode = $LASTEXITCODE
    if ($ExitCode -ne 0 -and (Test-Path $ResolvedReport)) {
        try {
            $Summary = Get-Content $ResolvedReport -Raw | ConvertFrom-Json
            $AllPassed = ($Summary.failed -eq 0) -and ($Summary.listOnly -or ($Summary.selected -gt 0 -and $Summary.passed -eq $Summary.selected))
            if ($AllPassed) {
                $ExitCode = 0
            }
        } catch {
        }
    }
} finally {
    Remove-Item Env:AS_SCRIPT_TEST_DIR -ErrorAction SilentlyContinue
    Remove-Item Env:AS_SCRIPT_TEST_FILTER -ErrorAction SilentlyContinue
    Remove-Item Env:AS_SCRIPT_TEST_LIST -ErrorAction SilentlyContinue
    Remove-Item Env:AS_SCRIPT_TEST_STOP_ON_FAIL -ErrorAction SilentlyContinue
    Remove-Item Env:AS_SCRIPT_TEST_REPORT -ErrorAction SilentlyContinue
    Remove-Item Env:AS_SCRIPT_TEST_DEBUG_PORT -ErrorAction SilentlyContinue
    Remove-Item Env:AS_SCRIPT_TEST_WAIT_FOR_DEBUGGER -ErrorAction SilentlyContinue
    Remove-Item Env:AS_SCRIPT_TEST_WAIT_TIMEOUT -ErrorAction SilentlyContinue
    if ($UsingTempReport -and (Test-Path $ResolvedReport)) {
        Remove-Item $ResolvedReport -Force -ErrorAction SilentlyContinue
    }
}

exit $ExitCode
