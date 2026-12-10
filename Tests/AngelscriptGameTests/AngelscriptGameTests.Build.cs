using System.IO;
using UnrealBuildTool;

public class AngelscriptGameTests : TestModuleRules
{
	static AngelscriptGameTests()
	{
		if (InTestMode)
		{
			TestMetadata = new Metadata();
			TestMetadata.TestName = "AngelscriptGame";
			TestMetadata.TestShortName = "Angelscript Game";
		}
	}

	public AngelscriptGameTests(ReadOnlyTargetRules Target) : base(Target, true)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bAllowUETypesInNamespaces = true;

		PrivateIncludePaths.Add(ModuleDirectory);
		PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "..", "AngelscriptRuntimeTests"));

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"ApplicationCore",
			"Json",
			"JsonUtilities",
			"Projects",
			"AngelscriptCore",
			"AngelscriptRuntime",
			"AngelscriptTestCode",
			"AngelscriptTestTypes",
		});
	}
}
