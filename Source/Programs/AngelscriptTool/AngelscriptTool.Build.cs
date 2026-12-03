using UnrealBuildTool;

public class AngelscriptTool : ModuleRules
{
	public AngelscriptTool(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bAllowUETypesInNamespaces = true;

		PublicIncludePathModuleNames.Add("Launch");

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"Json",
			"Projects",
			"AngelscriptCore",
			"AngelscriptToolCore",
		});
	}
}
