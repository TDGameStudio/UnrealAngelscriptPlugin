using UnrealBuildTool;

namespace UnrealBuildTool.Rules
{
	public class AngelscriptTestCode : ModuleRules
	{
		public AngelscriptTestCode(ReadOnlyTargetRules Target) : base(Target)
		{
			PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
			bUseUnity = true;
			PublicDefinitions.Add("WITH_ANGELSCRIPT_TESTS=" + ((Target.bBuildEditor || Target.Type == TargetType.Program) ? "1" : "0"));

			PublicIncludePaths.Add(ModuleDirectory);
			PrivateIncludePaths.Add(ModuleDirectory);

			PublicDependencyModuleNames.AddRange(new string[]
			{
				"Core",
			});
		}
	}
}
