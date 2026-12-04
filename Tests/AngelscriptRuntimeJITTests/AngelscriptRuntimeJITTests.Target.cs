using UnrealBuildBase;
using UnrealBuildTool;

[SupportedPlatforms(UnrealPlatformClass.Desktop)]
public class AngelscriptRuntimeJITTestsTarget : TestTargetRules
{
	public AngelscriptRuntimeJITTestsTarget(TargetInfo Target) : base(Target)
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
			BuildEnvironment = TargetBuildEnvironment.Shared;
			bBuildInSolutionByDefault = false;
			GlobalDefinitions.Clear();
		}
	}
}
