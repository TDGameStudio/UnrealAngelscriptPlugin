using System.IO;
using UnrealBuildTool;

public class AngelscriptPerfTests : TestModuleRules
{
	static AngelscriptPerfTests()
	{
		if (InTestMode)
		{
			TestMetadata = new Metadata();
			TestMetadata.TestName = "AngelscriptPerf";
			TestMetadata.TestShortName = "Angelscript Performance Compare";
		}
	}

	public AngelscriptPerfTests(ReadOnlyTargetRules Target) : base(Target, true)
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

		// Dynamically link sibling Runtime JIT backend plugins only when present on disk,
		// keeping Angelscript plugin modules 100% decoupled with zero reverse dependencies.
		string PluginsRoot = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", ".."));
		string[] OptionalBackendModules = new string[]
		{
			"AngelscriptMIRJIT",
			"AngelscriptLLVMJIT",
		};
		foreach (string BackendModule in OptionalBackendModules)
		{
			string PluginDir = Path.Combine(PluginsRoot, BackendModule);
			string UpluginFile = Path.Combine(PluginDir, BackendModule + ".uplugin");
			string SourceDir = Path.Combine(PluginDir, "Source", BackendModule);
			if (Directory.Exists(PluginDir) && File.Exists(UpluginFile) && Directory.Exists(SourceDir))
			{
				PrivateDependencyModuleNames.Add(BackendModule);
			}
		}
	}
}
