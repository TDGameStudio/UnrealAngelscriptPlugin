using UnrealBuildTool;

public class AngelscriptJITRunTests : TestModuleRules
{
	static AngelscriptJITRunTests()
	{
		if (InTestMode)
		{
			TestMetadata = new Metadata();
			TestMetadata.TestName = "AngelscriptJITRun";
			TestMetadata.TestShortName = "Angelscript JIT Run";
		}
	}

	public AngelscriptJITRunTests(ReadOnlyTargetRules Target) : base(Target, true)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bAllowUETypesInNamespaces = true;

		PrivateIncludePaths.Add(ModuleDirectory);
		PrivateIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "../AngelscriptJITGenTests"));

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
			"AngelscriptTestCore",
		});
	}
}
