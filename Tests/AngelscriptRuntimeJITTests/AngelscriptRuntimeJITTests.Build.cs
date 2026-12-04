using UnrealBuildTool;

public class AngelscriptRuntimeJITTests : TestModuleRules
{
	static AngelscriptRuntimeJITTests()
	{
		if (InTestMode)
		{
			TestMetadata = new Metadata();
			TestMetadata.TestName = "AngelscriptRuntimeJIT";
			TestMetadata.TestShortName = "Angelscript Runtime JIT";
		}
	}

	public AngelscriptRuntimeJITTests(ReadOnlyTargetRules Target) : base(Target, true)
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
