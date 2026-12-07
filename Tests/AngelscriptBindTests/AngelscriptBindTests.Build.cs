using UnrealBuildTool;

public class AngelscriptBindTests : TestModuleRules
{
	static AngelscriptBindTests()
	{
		if (InTestMode)
		{
			TestMetadata = new Metadata();
			TestMetadata.TestName = "AngelscriptBind";
			TestMetadata.TestShortName = "Angelscript Bind";
		}
	}

	public AngelscriptBindTests(ReadOnlyTargetRules Target) : base(Target, true)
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
