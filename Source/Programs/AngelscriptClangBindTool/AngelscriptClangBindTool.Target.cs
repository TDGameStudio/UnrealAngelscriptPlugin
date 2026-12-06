using UnrealBuildTool;

[SupportedPlatforms(UnrealPlatformClass.Desktop)]
public class AngelscriptClangBindToolTarget : TargetRules
{
	public AngelscriptClangBindToolTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Program;
		LinkType = TargetLinkType.Monolithic;
		LaunchModuleName = "AngelscriptClangBindTool";

		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;

		bBuildDeveloperTools = false;
		bCompileAgainstEngine = false;
		bCompileAgainstCoreUObject = false;
		bCompileAgainstApplicationCore = false;
		bBuildWithEditorOnlyData = false;
		bCompileWithPluginSupport = false;
		bCompileICU = false;
		bIsBuildingConsoleApplication = true;
		bUseLoggingInShipping = true;
		bUseChecksInShipping = true;

		// Clang recursive AST parsing of UE 5.8 C++20 headers requires >= 16 MB stack on Windows.
		AdditionalLinkerArguments = "/STACK:16777216";
	}
}
