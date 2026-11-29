using UnrealBuildBase;
using UnrealBuildTool;

[SupportedPlatforms(UnrealPlatformClass.Desktop)]
public class AngelscriptCoreTestsTarget : TestTargetRules
{
	public AngelscriptCoreTestsTarget(TargetInfo Target) : base(Target)
	{
		bNeverCompileAgainstEngine = true;
		bNeverCompileAgainstCoreUObject = true;
		bNeverCompileAgainstApplicationCore = true;
		bNeverCompileAgainstEditor = true;
		bCompileWithPluginSupport = false;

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
