using UnrealBuildTool;

namespace UnrealBuildTool.Rules
{
	public class AngelscriptTestTypes : ModuleRules
	{
		public AngelscriptTestTypes(ReadOnlyTargetRules Target) : base(Target)
		{
			PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

			PublicDependencyModuleNames.AddRange(new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
			});
		}
	}
}
