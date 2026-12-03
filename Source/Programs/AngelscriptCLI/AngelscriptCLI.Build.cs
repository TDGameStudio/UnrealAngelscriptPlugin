using UnrealBuildTool;

public class AngelscriptCLI : ModuleRules
{
	public AngelscriptCLI(ReadOnlyTargetRules Target) : base(Target)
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
