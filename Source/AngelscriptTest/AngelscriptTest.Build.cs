using System.IO;
using UnrealBuildBase;
using UnrealBuildTool;

namespace UnrealBuildTool.Rules
{
	public class AngelscriptTest : ModuleRules
	{
		public AngelscriptTest(ReadOnlyTargetRules Target) : base(Target)
		{
			PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
			bUseUnity = true;
			PrivateDefinitions.Add("AS_ENABLE_EDITOR_JITTED_CODE=1");

			PublicIncludePaths.Add(ModuleDirectory);
			PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Bindings", "Support"));
			PrivateIncludePaths.Add(ModuleDirectory);
			PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "Bindings", "Support"));

			PublicDependencyModuleNames.AddRange(new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"AngelscriptCore",
				"AngelscriptRuntime",
				"AngelscriptTestCode",
				"AngelscriptTestTypes",
			});

			// Keep private module header dependencies available whenever AngelscriptTest itself is compiled
			// so test TUs whose #includes precede #if WITH_ANGELSCRIPT_TESTS still compile cleanly when
			// bCompileAngelscriptTests=false strips all test bodies.
			PrivateDependencyModuleNames.Add("Projects");
			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"EnhancedInput",
				"InputCore",
				"Json",
				"JsonUtilities",
				"Slate",
				"SlateCore",
				"UMG",
			});

			if (Target.bBuildEditor)
			{
				if (!PrivateDependencyModuleNames.Contains("CQTest"))
				{
					PrivateDependencyModuleNames.Add("CQTest");
				}
				PrivateDependencyModuleNames.Add("PropertyBindingUtils");
				if (!PrivateDependencyModuleNames.Contains("AngelscriptEditor"))
				{
					PrivateDependencyModuleNames.Add("AngelscriptEditor");
				}
				// Native UE reinstancing oracle calls FBlueprintCompilationManager.
				PrivateDependencyModuleNames.Add("Kismet");
				// PIE source-reload tests observe actual file notifications independently.
				PrivateDependencyModuleNames.Add("DirectoryWatcher");
				PrivateDependencyModuleNames.Add("UMGEditor");
				PrivateDependencyModuleNames.Add("MovieScene");
				PrivateDependencyModuleNames.Add("MovieSceneTracks");
				if (!PrivateDependencyModuleNames.Contains("UnrealEd"))
				{
					PrivateDependencyModuleNames.Add("UnrealEd");
				}
				if (!PrivateDependencyModuleNames.Contains("BlueprintGraph"))
				{
					PrivateDependencyModuleNames.Add("BlueprintGraph");
				}
				if (!PrivateDependencyModuleNames.Contains("Networking"))
				{
					PrivateDependencyModuleNames.Add("Networking");
				}
				if (!PrivateDependencyModuleNames.Contains("Sockets"))
				{
					PrivateDependencyModuleNames.Add("Sockets");
				}
			}
		}
	}
}
