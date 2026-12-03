using UnrealBuildTool;

public class AngelscriptToolCore : ModuleRules
{
	public AngelscriptToolCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bAllowUETypesInNamespaces = true;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"Json",
			"AngelscriptCore",
		});
	}
}
