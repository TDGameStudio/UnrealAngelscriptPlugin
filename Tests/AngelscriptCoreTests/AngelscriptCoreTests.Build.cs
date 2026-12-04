using UnrealBuildTool;

public class AngelscriptCoreTests : TestModuleRules
{
	static AngelscriptCoreTests()
	{
		if (InTestMode)
		{
			TestMetadata = new Metadata();
			TestMetadata.TestName = "AngelscriptCore";
			TestMetadata.TestShortName = "Angelscript Core";
		}
	}

	public AngelscriptCoreTests(ReadOnlyTargetRules Target) : base(Target, true)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bAllowUETypesInNamespaces = true;

		PrivateIncludePaths.Add(ModuleDirectory);

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"Json",
			"AngelscriptCore",
			"AngelscriptTestCode",
		});
	}
}
