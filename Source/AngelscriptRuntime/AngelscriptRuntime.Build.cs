using System;
using System.IO;
using UnrealBuildTool;

namespace UnrealBuildTool.Rules
{
	internal enum AngelscriptBindingMode
	{
		Reflection,
		UHTGenerated,
	}

	internal static class AngelscriptBuildSettings
	{
		private const string CompileOptionsSection = "/Script/AngelscriptRuntime.AngelscriptCompileOptions";
		private const string CompileOptionsFileName = "DefaultAngelscriptCompileOptions.ini";

		internal static bool ShouldCompileTests(ReadOnlyTargetRules Target, ModuleRules Rules)
		{
			if (!Target.bBuildEditor && Target.Type != TargetType.Program)
			{
				return false;
			}

			return ReadBooleanCompileOption(Target, Rules, "bCompileAngelscriptTests", false);
		}

		internal static AngelscriptBindingMode ReadBindingMode(ReadOnlyTargetRules Target, ModuleRules Rules)
		{
			string ModeValue = ReadStringCompileOption(Target, Rules, "BindingMode", "UHTGenerated");
			if (ModeValue.Equals("Reflection", StringComparison.OrdinalIgnoreCase))
			{
				return AngelscriptBindingMode.Reflection;
			}
			if (ModeValue.Equals("UHTGenerated", StringComparison.OrdinalIgnoreCase))
			{
				return AngelscriptBindingMode.UHTGenerated;
			}

			throw new BuildException(
				"Unknown Angelscript BindingMode '{0}'. Expected Reflection or UHTGenerated.",
				ModeValue);
		}

		private static bool ReadBooleanCompileOption(
			ReadOnlyTargetRules Target,
			ModuleRules Rules,
			string SettingName,
			bool DefaultValue)
		{
			string RawValue = ReadStringCompileOption(Target, Rules, SettingName, DefaultValue ? "true" : "false");
			return RawValue.Equals("true", StringComparison.OrdinalIgnoreCase)
				|| RawValue.Equals("1", StringComparison.OrdinalIgnoreCase)
				|| RawValue.Equals("yes", StringComparison.OrdinalIgnoreCase);
		}

		private static string ReadStringCompileOption(
			ReadOnlyTargetRules Target,
			ModuleRules Rules,
			string SettingName,
			string DefaultValue)
		{
			string Result = DefaultValue;

			// Layer 1: plugin baseline DefaultAngelscriptCompileOptions.ini
			string PluginConfigPath = ResolvePluginConfigPath(Rules);
			if (!string.IsNullOrEmpty(PluginConfigPath))
			{
				RegisterExternalDependency(Rules, PluginConfigPath);
				if (TryReadIniKey(PluginConfigPath, CompileOptionsSection, SettingName, out string PluginValue))
				{
					Result = PluginValue;
				}
			}

			// Layer 2: project override DefaultAngelscriptCompileOptions.ini
			if (Target.ProjectFile != null)
			{
				string ProjectDirectory = Path.GetDirectoryName(Target.ProjectFile.FullName);
				if (!string.IsNullOrEmpty(ProjectDirectory))
				{
					string ProjectConfigPath = Path.Combine(ProjectDirectory, "Config", CompileOptionsFileName);
					RegisterExternalDependency(Rules, ProjectConfigPath);
					if (TryReadIniKey(ProjectConfigPath, CompileOptionsSection, SettingName, out string ProjectValue))
					{
						Result = ProjectValue;
					}
				}
			}

			return Result;
		}

		private static string ResolvePluginConfigPath(ModuleRules Rules)
		{
			if (string.IsNullOrEmpty(Rules.PluginDirectory))
			{
				return null;
			}

			return Path.Combine(Rules.PluginDirectory, "Config", CompileOptionsFileName);
		}

		private static void RegisterExternalDependency(ModuleRules Rules, string PathToTrack)
		{
			if (!Rules.ExternalDependencies.Contains(PathToTrack))
			{
				Rules.ExternalDependencies.Add(PathToTrack);
			}
		}

		private static bool TryReadIniKey(string ConfigPath, string SectionName, string KeyName, out string OutValue)
		{
			OutValue = null;
			if (!File.Exists(ConfigPath))
			{
				return false;
			}

			bool bInSection = false;
			bool bFound = false;
			foreach (string RawLine in File.ReadAllLines(ConfigPath))
			{
				string Line = RawLine.Trim();
				if (Line.Length == 0 || Line.StartsWith(";") || Line.StartsWith("#"))
				{
					continue;
				}
				if (Line.StartsWith("[") && Line.EndsWith("]"))
				{
					bInSection = string.Equals(
						Line.Substring(1, Line.Length - 2),
						SectionName,
						StringComparison.Ordinal);
					continue;
				}
				if (!bInSection)
				{
					continue;
				}

				int SeparatorIndex = Line.IndexOf('=');
				if (SeparatorIndex <= 0)
				{
					continue;
				}

				string Key = Line.Substring(0, SeparatorIndex).Trim();
				if (!string.Equals(Key, KeyName, StringComparison.OrdinalIgnoreCase))
				{
					continue;
				}

				OutValue = Line.Substring(SeparatorIndex + 1).Trim();
				bFound = true;
			}

			return bFound;
		}
	}

	public class AngelscriptRuntime : ModuleRules
	{
		public AngelscriptRuntime(ReadOnlyTargetRules Target) : base(Target)
		{
			PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
			NumIncludedBytesPerUnityCPPOverride = 131072;

			AngelscriptBindingMode BindingMode = AngelscriptBuildSettings.ReadBindingMode(Target, this);
			bool bIsEngineInstalled = File.Exists(Path.Combine(EngineDirectory, "Build", "InstalledBuild.txt"));
			bool bWithUhtBinding = (BindingMode == AngelscriptBindingMode.UHTGenerated);
			bool bWithUhtEngineBinding = bWithUhtBinding && !bIsEngineInstalled && Target.Type != TargetType.Program;
			PublicDefinitions.Add("WITH_ANGELSCRIPT=1");
			PublicDefinitions.Add("ANGELSCRIPT_RUNTIME_UNITTEST_POLICY_OWNER=1");
			PublicDefinitions.Add("WITH_UHT_BINDING=" + (bWithUhtBinding ? "1" : "0"));
			PublicDefinitions.Add("WITH_UHT_ENGINE_BINDING=" + (bWithUhtEngineBinding ? "1" : "0"));

			PublicIncludePaths.Add(ModuleDirectory);
			PrivateIncludePaths.Add(ModuleDirectory);
			PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Core"));
			PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "Core"));
			PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Core", "Commandlets"));
			PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "Core", "Commandlets"));
			PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "angelscript"));

			if (Target.Configuration == UnrealTargetConfiguration.Debug || Target.Configuration == UnrealTargetConfiguration.DebugGame)
			{
				OptimizeCode = CodeOptimization.Never;
			}

			PublicDependencyModuleNames.AddRange(new string[]
			{
				"AngelscriptCore",
				"ApplicationCore",
				"Core",
				"CoreUObject",
				"Engine",
				"EngineSettings",
				"DeveloperSettings",
				"Json",
				"JsonUtilities",
			});

			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"AIModule",
				"NavigationSystem",
				"NetCore",
				"Landscape",
				"Networking",
				"Sockets",
				"InputCore",
				"SlateCore",
				"Slate",
				"UMG",
				"TraceLog",
				"AssetRegistry",
				"Projects",
				"PhysicsCore",
				"CoreOnline",
				"EnhancedInput",
			});

			if (Target.bBuildEditor)
			{
				PrivateDependencyModuleNames.AddRange(new string[]
				{
					"UnrealEd",
					"EditorSubsystem",
					"UMGEditor",
				});
			}
		}
	}
}
