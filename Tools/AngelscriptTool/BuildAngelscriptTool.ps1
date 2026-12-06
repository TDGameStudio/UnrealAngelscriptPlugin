[CmdletBinding()]
param(
	[ValidateSet("Development", "Shipping", "DebugGame")]
	[string]$Configuration = "Development",
	[ValidateSet("All", "CLI", "DLL", "ClangBind")]
	[string]$Target = "All",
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
	$ProjectFile = Join-Path $ProjectDir "AngelscriptProject.uproject"
}

$Dotnet = Get-ChildItem (Join-Path $EngineRoot "Engine\Binaries\ThirdParty\DotNet") -Recurse -Filter "dotnet.exe" |
	Where-Object { $_.FullName -like "*win-x64*" } |
	Select-Object -First 1 -ExpandProperty FullName
if (-not $Dotnet)
{
	throw "Could not find win-x64 dotnet.exe under $EngineRoot"
}

$Ubt = Join-Path $EngineRoot "Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll"
if (-not (Test-Path $Ubt))
{
	throw "UnrealBuildTool.dll not found at $Ubt"
}

$TargetsToBuild = @()
if ($Target -eq "All" -or $Target -eq "CLI") { $TargetsToBuild += "AngelscriptCLI" }
if ($Target -eq "All" -or $Target -eq "DLL") { $TargetsToBuild += "AngelscriptTool" }
if ($Target -eq "ClangBind") { $TargetsToBuild += "AngelscriptClangBindTool" }

# UBT scans <Project>/Intermediate/Source for project-scoped .Target.cs files, while plugin
# modules under <Plugin>/Source/** (.Build.cs) are discovered automatically. Stage the plugin's
# canonical Program .Target.cs files into <Project>/Intermediate/Source for the duration of the build.
$IntermediateSourceDir = Join-Path $ProjectDir "Intermediate\Source"
New-Item -ItemType Directory -Force -Path $IntermediateSourceDir | Out-Null
$StagedTargetFiles = @()

try
{
	foreach ($TargetName in $TargetsToBuild)
	{
		$SrcTarget = Join-Path $PluginRoot "Source\Programs\$TargetName\$TargetName.Target.cs"
		if (-not (Test-Path $SrcTarget))
		{
			throw "Canonical Target.cs not found: $SrcTarget"
		}
		$DstTarget = Join-Path $IntermediateSourceDir "$TargetName.Target.cs"
		Copy-Item -Path $SrcTarget -Destination $DstTarget -Force
		$StagedTargetFiles += $DstTarget
	}

	foreach ($TargetName in $TargetsToBuild)
	{
		Write-Host "[BuildAngelscriptTool] Building $TargetName (Win64 $Configuration)..."
		& $Dotnet $Ubt $TargetName Win64 $Configuration "-Project=$ProjectFile" -NoMutex -NoUBA -Progress
		if ($LASTEXITCODE -ne 0)
		{
			throw "UBT build failed for $TargetName with exit code $LASTEXITCODE"
		}
	}
}
finally
{
	foreach ($Staged in $StagedTargetFiles)
	{
		if (Test-Path $Staged)
		{
			Remove-Item -Path $Staged -Force -ErrorAction SilentlyContinue
		}
	}
}

$Suffix = if ($Configuration -eq "Development") { "" } else { "-Win64-$Configuration" }
$BinDir = Join-Path $ProjectDir "Binaries\Win64"
Write-Host "[BuildAngelscriptTool] Done. Output directory: $BinDir"
if ($TargetsToBuild -contains "AngelscriptCLI")
{
	Write-Host "  CLI: $(Join-Path $BinDir "AngelscriptCLI$Suffix.exe")"
}
if ($TargetsToBuild -contains "AngelscriptTool")
{
	Write-Host "  DLL: $(Join-Path $BinDir "AngelscriptTool$Suffix.dll")"
}
