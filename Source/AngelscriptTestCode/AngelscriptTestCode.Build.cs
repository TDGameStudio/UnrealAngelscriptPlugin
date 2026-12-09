using UnrealBuildTool;

namespace UnrealBuildTool.Rules
{
	public class AngelscriptTestCode : ModuleRules
	{
		public AngelscriptTestCode(ReadOnlyTargetRules Target) : base(Target)
		{
			PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
			bUseUnity = true;
			PublicDefinitions.Add("WITH_ANGELSCRIPT_TESTS=" + (AngelscriptBuildSettings.ShouldCompileTests(Target, this) ? "1" : "0"));

			PublicIncludePaths.Add(ModuleDirectory);
			PrivateIncludePaths.Add(ModuleDirectory);

			PublicDependencyModuleNames.AddRange(new string[]
			{
				"Core",
			});
		}
	}
}
