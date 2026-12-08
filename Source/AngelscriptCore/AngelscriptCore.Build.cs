using System.IO;
using UnrealBuildTool;

namespace UnrealBuildTool.Rules
{
	public class AngelscriptCore : ModuleRules
	{
		public AngelscriptCore(ReadOnlyTargetRules Target) : base(Target)
		{
			PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
			NumIncludedBytesPerUnityCPPOverride = 131072;

			if (Target.LinkType == TargetLinkType.Modular)
			{
				PrivateDefinitions.Add("ANGELSCRIPT_EXPORT=1");
				PublicDefinitions.Add("ANGELSCRIPT_DLL_LIBRARY_IMPORT=1");
			}
			PublicDefinitions.Add("AS_REFERENCE_DEBUGGING=" + (Target.bBuildEditor ? "1" : "0"));
			PublicDefinitions.Add("WITH_AS_DEBUGSERVER=" + (Target.Configuration != UnrealTargetConfiguration.Shipping ? "1" : "0"));
			PublicDefinitions.Add("WITH_ANGELSCRIPT_UNITTESTS=0");
			PublicDefinitions.Add("WITH_ANGELSCRIPT_TESTS=" + ((Target.bBuildEditor || Target.Type == TargetType.Program) ? "1" : "0"));

			PublicIncludePaths.Add(ModuleDirectory);
			PrivateIncludePaths.Add(ModuleDirectory);
			PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Core"));
			PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "Core"));
			PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "angelscript"));
			PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "angelscript"));
			PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "angelscript", "bytecode"));
			PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "angelscript", "bytecode"));
			PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "angelscript", "definitions"));
			PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "angelscript", "definitions"));
			PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "angelscript", "vm"));
			PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "angelscript", "vm"));

			if (Target.Configuration == UnrealTargetConfiguration.Debug || Target.Configuration == UnrealTargetConfiguration.DebugGame)
			{
				OptimizeCode = CodeOptimization.Never;
			}

			PublicDependencyModuleNames.AddRange(new string[]
			{
				"Core",
				"Json",
			});
		}
	}
}
