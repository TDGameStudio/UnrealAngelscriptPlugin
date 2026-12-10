using UnrealBuildTool;

public class AngelscriptRuntimeTests : TestModuleRules
{
	static AngelscriptRuntimeTests()
	{
		if (InTestMode)
		{
			TestMetadata = new Metadata();
			TestMetadata.TestName = "AngelscriptRuntime";
			TestMetadata.TestShortName = "Angelscript Runtime";
		}
	}

	public AngelscriptRuntimeTests(ReadOnlyTargetRules Target) : base(Target, true)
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
			"Networking",
			"Projects",
			"Sockets",
			"AngelscriptCore",
			"AngelscriptRuntime",
			"AngelscriptTestCode",
			"AngelscriptTestTypes",
		});
	}
}
