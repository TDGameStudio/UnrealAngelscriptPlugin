using System.IO;
using UnrealBuildTool;

public class AngelscriptCLI : ModuleRules
{
	public AngelscriptCLI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bAllowUETypesInNamespaces = true;

		PublicIncludePathModuleNames.Add("Launch");
		PrivateIncludePaths.Add(Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "AngelscriptTool")));

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"Json",
			"Projects",
			"AngelscriptCore",
		});
	}
}
