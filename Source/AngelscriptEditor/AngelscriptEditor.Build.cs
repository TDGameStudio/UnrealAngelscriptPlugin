using System.IO;
using UnrealBuildTool;

namespace UnrealBuildTool.Rules
{
	public class AngelscriptEditor : ModuleRules
	{
		public AngelscriptEditor(ReadOnlyTargetRules Target) : base(Target)
		{
			PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

			PublicIncludePaths.Add(ModuleDirectory);
			PrivateIncludePaths.Add(ModuleDirectory);

			PublicDependencyModuleNames.AddRange(new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"UnrealEd",
				"EditorSubsystem",
				"AngelscriptCore",
				"AngelscriptRuntime",
				"BlueprintGraph",
				"Kismet",
				"DirectoryWatcher",
				"Slate",
				"SlateCore",
				"AssetTools",
				"AssetRegistry",
            });

			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"Projects",
				"Settings",
				"UMG",
				"LevelEditor",
				"PlacementMode",
				"PropertyEditor",
				"ContentBrowser",
				"ToolMenus",
				"ToolWidgets",
				"Json",
				"JsonUtilities",
				"ImageWrapper",
				"NavigationSystem",
				"CQTest",
				"AutomationController",
            });

			if (Target.Platform == UnrealTargetPlatform.Win64)
			{
				PrivateDependencyModuleNames.Add("LiveCoding");
			}
		}
	}
}
