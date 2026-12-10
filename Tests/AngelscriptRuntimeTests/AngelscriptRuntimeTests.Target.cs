using UnrealBuildBase;
using UnrealBuildTool;

[SupportedPlatforms(UnrealPlatformClass.Desktop)]
public class AngelscriptRuntimeTestsTarget : TestTargetRules
{
	public AngelscriptRuntimeTestsTarget(TargetInfo Target) : base(Target)
	{
		bCompileAgainstCoreUObject = true;
		bCompileAgainstEngine = true;
		bTestsRequireEngine = true;
		bCompileAgainstApplicationCore = true;
		bNeverCompileAgainstEditor = true;
		bCompileWithPluginSupport = true;
		bCompileICU = true;
		bMockEngineDefaults = true;
		bUsePlatformFileStub = true;

		if (Unreal.IsEngineInstalled())
		{
			// LowLevelTests require a source build of Unreal Engine to compile.
			// Avoid breaking GenerateProjectFiles when the plugin is opened under an Installed Build.
			BuildEnvironment = TargetBuildEnvironment.Shared;
			bBuildInSolutionByDefault = false;
			GlobalDefinitions.Clear();
		}
	}
}
