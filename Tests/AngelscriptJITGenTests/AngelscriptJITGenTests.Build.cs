using UnrealBuildTool;

public class AngelscriptJITGenTests : TestModuleRules
{
	static AngelscriptJITGenTests()
	{
		if (InTestMode)
		{
			TestMetadata = new Metadata();
			TestMetadata.TestName = "AngelscriptJITGen";
			TestMetadata.TestShortName = "Angelscript JIT Gen";
		}
	}

	public AngelscriptJITGenTests(ReadOnlyTargetRules Target) : base(Target, true)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bAllowUETypesInNamespaces = true;

		PrivateIncludePaths.Add(ModuleDirectory);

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
		});
	}
}
