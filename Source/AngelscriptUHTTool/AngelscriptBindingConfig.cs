using System;
using System.Collections.Generic;
using System.IO;
using EpicGames.UHT.Types;
using EpicGames.UHT.Utils;

namespace AngelscriptUHTTool;

internal enum AngelscriptBindingMode
{
	Reflection,
	UHTGenerated,
}

internal enum AngelscriptModuleBindingPolicy
{
	Blacklist,
	Whitelist,
}

internal enum AngelscriptModuleTargetScope
{
	Runtime,
	EditorOnly,
}

internal enum AngelscriptMemberAccess
{
	Public,
	Protected,
}

internal sealed class AngelscriptModuleBindingRules
{
	public string ModuleName { get; }
	public AngelscriptModuleTargetScope TargetScope { get; set; } = AngelscriptModuleTargetScope.Runtime;
	public AngelscriptModuleBindingPolicy Policy { get; set; } = AngelscriptModuleBindingPolicy.Blacklist;
	public AngelscriptMemberAccess MemberAccess { get; set; } = AngelscriptMemberAccess.Public;
	public bool AllowPrivate { get; set; }

	public List<string> IncludeHeaders { get; } = [];
	public List<string> ExcludeHeaders { get; } = [];
	public List<string> IncludeTypes { get; } = [];
	public List<string> ExcludeTypes { get; } = [];
	public List<string> IncludeFunctions { get; } = [];
	public List<string> ExcludeFunctions { get; } = [];
	public List<string> IncludeFields { get; } = [];
	public List<string> ExcludeFields { get; } = [];
	public List<string> IncludeGlobals { get; } = [];
	public List<string> ExcludeGlobals { get; } = [];

	public AngelscriptModuleBindingRules(string moduleName)
	{
		ModuleName = moduleName;
	}
}

internal sealed class AngelscriptBindingConfigData
{
	public AngelscriptBindingMode BindingMode { get; set; } = AngelscriptBindingMode.UHTGenerated;
	public bool AutoRefreshBindings { get; set; } = true;
	public bool CompileTests { get; set; }

	public HashSet<string> BindingModules { get; } = new(StringComparer.OrdinalIgnoreCase);
	public HashSet<string> HandBoundValueTypes { get; } = new(StringComparer.Ordinal);
	public bool EnableOperatorBindings { get; set; } = true;
	public List<string> GlobalExcludeHeaders { get; } = [];
	public List<string> GlobalExcludeTypes { get; } = [];
	public List<string> GlobalExcludeFunctions { get; } = [];
	public List<string> GlobalExcludeFields { get; } = [];
	public List<string> GlobalExcludeGlobals { get; } = [];

	public Dictionary<string, AngelscriptModuleBindingRules> ModuleRules { get; } = new(StringComparer.OrdinalIgnoreCase);
	public List<string> LoadedConfigFiles { get; } = [];
	public string? PluginDirectory { get; set; }
	public string? ProjectDirectory { get; set; }

	public AngelscriptModuleBindingRules GetOrCreateModuleRules(string moduleName)
	{
		if (!ModuleRules.TryGetValue(moduleName, out AngelscriptModuleBindingRules? rules))
		{
			rules = new AngelscriptModuleBindingRules(moduleName);
			ModuleRules[moduleName] = rules;
		}
		return rules;
	}
}

internal static class AngelscriptBindingConfig
{
	private const string CompileOptionsSection = "/Script/AngelscriptRuntime.AngelscriptCompileOptions";
	private const string BindingRulesSection = "/Script/AngelscriptRuntime.AngelscriptBindingRules";
	private const string ModuleSectionPrefix = "AngelscriptBindings.Module.";
	private const string CompileOptionsFileName = "DefaultAngelscriptCompileOptions.ini";
	private const string BindingRulesFileName = "DefaultAngelscriptBindings.ini";

	internal static AngelscriptBindingConfigData Load(IUhtExportFactory factory)
	{
		AngelscriptBindingConfigData data = new()
		{
			PluginDirectory = ResolvePluginDirectory(factory),
			ProjectDirectory = ResolveProjectDirectory(factory),
		};

		// Layer 1: plugin baseline
		if (!string.IsNullOrEmpty(data.PluginDirectory))
		{
			string pluginCompileIni = Path.Combine(data.PluginDirectory, "Config", CompileOptionsFileName);
			string pluginBindingsIni = Path.Combine(data.PluginDirectory, "Config", BindingRulesFileName);
			RegisterExternalConfig(factory, data, pluginCompileIni);
			RegisterExternalConfig(factory, data, pluginBindingsIni);
			ApplyCompileOptionsFile(pluginCompileIni, data);
			ApplyBindingRulesFile(pluginBindingsIni, data);
		}

		// Layer 2: project override
		if (!string.IsNullOrEmpty(data.ProjectDirectory))
		{
			string projectCompileIni = Path.Combine(data.ProjectDirectory, "Config", CompileOptionsFileName);
			string projectBindingsIni = Path.Combine(data.ProjectDirectory, "Config", BindingRulesFileName);
			RegisterExternalConfig(factory, data, projectCompileIni);
			RegisterExternalConfig(factory, data, projectBindingsIni);
			ApplyCompileOptionsFile(projectCompileIni, data);
			ApplyBindingRulesFile(projectBindingsIni, data);
		}

		return data;
	}

	private static void RegisterExternalConfig(IUhtExportFactory factory, AngelscriptBindingConfigData data, string filePath)
	{
		if (File.Exists(filePath))
		{
			string fullPath = Path.GetFullPath(filePath);
			data.LoadedConfigFiles.Add(fullPath);
			factory.AddExternalDependency(fullPath);
		}
	}

	internal static UhtModule? FindRuntimeModule(IUhtExportFactory factory)
	{
		foreach (UhtModule module in factory.Session.Modules)
		{
			if (string.Equals(module.ShortName, "AngelscriptRuntime", StringComparison.OrdinalIgnoreCase))
			{
				return module;
			}
		}
		return null;
	}

	private static string? ResolvePluginDirectory(IUhtExportFactory factory)
	{
		UhtModule? runtimeModule = FindRuntimeModule(factory);
		if (runtimeModule == null || string.IsNullOrEmpty(runtimeModule.Module.BaseDirectory))
		{
			return null;
		}

		DirectoryInfo? dir = new(runtimeModule.Module.BaseDirectory);
		while (dir != null)
		{
			if (File.Exists(Path.Combine(dir.FullName, "Angelscript.uplugin")))
			{
				return dir.FullName;
			}
			dir = dir.Parent;
		}

		return null;
	}

	private static string? ResolveProjectDirectory(IUhtExportFactory factory)
	{
		string? projectFile = factory.Session.ProjectFile;
		if (!string.IsNullOrEmpty(projectFile))
		{
			return Path.GetDirectoryName(projectFile);
		}
		return null;
	}

	private static void ApplyCompileOptionsFile(string filePath, AngelscriptBindingConfigData data)
	{
		if (!File.Exists(filePath))
		{
			return;
		}

		bool inSection = false;
		foreach (string rawLine in File.ReadAllLines(filePath))
		{
			string line = rawLine.Trim();
			if (line.Length == 0 || line.StartsWith(';') || line.StartsWith('#'))
			{
				continue;
			}
			if (line.StartsWith('[') && line.EndsWith(']'))
			{
				inSection = string.Equals(line[1..^1], CompileOptionsSection, StringComparison.Ordinal);
				continue;
			}
			if (!inSection)
			{
				continue;
			}

			if (!TryParseKeyValue(line, out char op, out string key, out string value) || op != '\0')
			{
				continue;
			}

			if (key.Equals("BindingMode", StringComparison.OrdinalIgnoreCase))
			{
				if (value.Equals("Reflection", StringComparison.OrdinalIgnoreCase))
				{
					data.BindingMode = AngelscriptBindingMode.Reflection;
				}
				else if (value.Equals("UHTGenerated", StringComparison.OrdinalIgnoreCase))
				{
					data.BindingMode = AngelscriptBindingMode.UHTGenerated;
				}
				else
				{
					throw new InvalidDataException($"Unknown BindingMode '{value}' in '{filePath}'. Expected Reflection or UHTGenerated.");
				}
			}
			else if (key.Equals("bAutoRefreshBindings", StringComparison.OrdinalIgnoreCase))
			{
				data.AutoRefreshBindings = ParseBool(value);
			}
			else if (key.Equals("bCompileAngelscriptTests", StringComparison.OrdinalIgnoreCase))
			{
				data.CompileTests = ParseBool(value);
			}
		}
	}

	private static void ApplyBindingRulesFile(string filePath, AngelscriptBindingConfigData data)
	{
		if (!File.Exists(filePath))
		{
			return;
		}

		string currentSection = string.Empty;
		foreach (string rawLine in File.ReadAllLines(filePath))
		{
			string line = rawLine.Trim();
			if (line.Length == 0 || line.StartsWith(';') || line.StartsWith('#'))
			{
				continue;
			}
			if (line.StartsWith('[') && line.EndsWith(']'))
			{
				currentSection = line[1..^1].Trim();
				continue;
			}

			if (!TryParseKeyValue(line, out char op, out string key, out string value))
			{
				continue;
			}

			if (string.Equals(currentSection, BindingRulesSection, StringComparison.Ordinal))
			{
				if (key.Equals("BindingModules", StringComparison.OrdinalIgnoreCase))
				{
					ApplySetOp(data.BindingModules, op, value);
				}
				else if (key.Equals("HandBoundValueTypes", StringComparison.OrdinalIgnoreCase))
				{
					ApplySetOp(data.HandBoundValueTypes, op, value);
				}
				else if (key.Equals("bEnableOperatorBindings", StringComparison.OrdinalIgnoreCase))
				{
					data.EnableOperatorBindings = ParseBool(value);
				}
				else if (key.Equals("ExcludeHeaders", StringComparison.OrdinalIgnoreCase))
				{
					ApplyListOp(data.GlobalExcludeHeaders, op, value);
				}
				else if (key.Equals("ExcludeTypes", StringComparison.OrdinalIgnoreCase))
				{
					ApplyListOp(data.GlobalExcludeTypes, op, value);
				}
				else if (key.Equals("ExcludeFunctions", StringComparison.OrdinalIgnoreCase))
				{
					ApplyListOp(data.GlobalExcludeFunctions, op, value);
				}
				else if (key.Equals("ExcludeFields", StringComparison.OrdinalIgnoreCase))
				{
					ApplyListOp(data.GlobalExcludeFields, op, value);
				}
				else if (key.Equals("ExcludeGlobals", StringComparison.OrdinalIgnoreCase))
				{
					ApplyListOp(data.GlobalExcludeGlobals, op, value);
				}
			}
			else if (currentSection.StartsWith(ModuleSectionPrefix, StringComparison.OrdinalIgnoreCase))
			{
				string modName = currentSection[ModuleSectionPrefix.Length..].Trim();
				if (modName.Length == 0)
				{
					continue;
				}
				AngelscriptModuleBindingRules rules = data.GetOrCreateModuleRules(modName);
				ApplyModuleRuleEntry(rules, op, key, value, filePath);
			}
		}
	}

	private static void ApplyModuleRuleEntry(
		AngelscriptModuleBindingRules rules,
		char op,
		string key,
		string value,
		string filePath)
	{
		if (key.Equals("TargetScope", StringComparison.OrdinalIgnoreCase))
		{
			if (value.Equals("Runtime", StringComparison.OrdinalIgnoreCase))
			{
				rules.TargetScope = AngelscriptModuleTargetScope.Runtime;
			}
			else if (value.Equals("EditorOnly", StringComparison.OrdinalIgnoreCase))
			{
				rules.TargetScope = AngelscriptModuleTargetScope.EditorOnly;
			}
			else
			{
				throw new InvalidDataException($"Unknown TargetScope '{value}' in '{filePath}'.");
			}
		}
		else if (key.Equals("Policy", StringComparison.OrdinalIgnoreCase))
		{
			if (value.Equals("Blacklist", StringComparison.OrdinalIgnoreCase))
			{
				rules.Policy = AngelscriptModuleBindingPolicy.Blacklist;
			}
			else if (value.Equals("Whitelist", StringComparison.OrdinalIgnoreCase))
			{
				rules.Policy = AngelscriptModuleBindingPolicy.Whitelist;
			}
			else
			{
				throw new InvalidDataException($"Unknown Policy '{value}' in '{filePath}'.");
			}
		}
		else if (key.Equals("MemberAccess", StringComparison.OrdinalIgnoreCase))
		{
			if (value.Equals("Public", StringComparison.OrdinalIgnoreCase))
			{
				rules.MemberAccess = AngelscriptMemberAccess.Public;
			}
			else if (value.Equals("Protected", StringComparison.OrdinalIgnoreCase))
			{
				rules.MemberAccess = AngelscriptMemberAccess.Protected;
			}
			else
			{
				throw new InvalidDataException($"Unknown MemberAccess '{value}' in '{filePath}'.");
			}
		}
		else if (key.Equals("AllowPrivate", StringComparison.OrdinalIgnoreCase))
		{
			rules.AllowPrivate = ParseBool(value);
		}
		else if (key.Equals("IncludeHeaders", StringComparison.OrdinalIgnoreCase))
		{
			ApplyListOp(rules.IncludeHeaders, op, value);
		}
		else if (key.Equals("ExcludeHeaders", StringComparison.OrdinalIgnoreCase))
		{
			ApplyListOp(rules.ExcludeHeaders, op, value);
		}
		else if (key.Equals("IncludeTypes", StringComparison.OrdinalIgnoreCase))
		{
			ApplyListOp(rules.IncludeTypes, op, value);
		}
		else if (key.Equals("ExcludeTypes", StringComparison.OrdinalIgnoreCase))
		{
			ApplyListOp(rules.ExcludeTypes, op, value);
		}
		else if (key.Equals("IncludeFunctions", StringComparison.OrdinalIgnoreCase))
		{
			ApplyListOp(rules.IncludeFunctions, op, value);
		}
		else if (key.Equals("ExcludeFunctions", StringComparison.OrdinalIgnoreCase))
		{
			ApplyListOp(rules.ExcludeFunctions, op, value);
		}
		else if (key.Equals("IncludeFields", StringComparison.OrdinalIgnoreCase))
		{
			ApplyListOp(rules.IncludeFields, op, value);
		}
		else if (key.Equals("ExcludeFields", StringComparison.OrdinalIgnoreCase))
		{
			ApplyListOp(rules.ExcludeFields, op, value);
		}
		else if (key.Equals("IncludeGlobals", StringComparison.OrdinalIgnoreCase))
		{
			ApplyListOp(rules.IncludeGlobals, op, value);
		}
		else if (key.Equals("ExcludeGlobals", StringComparison.OrdinalIgnoreCase))
		{
			ApplyListOp(rules.ExcludeGlobals, op, value);
		}
	}

	private static bool TryParseKeyValue(string line, out char op, out string key, out string value)
	{
		op = '\0';
		key = string.Empty;
		value = string.Empty;
		int sep = line.IndexOf('=');
		if (sep <= 0)
		{
			return false;
		}
		string rawKey = line[..sep].Trim();
		if (rawKey.Length == 0)
		{
			return false;
		}
		if (rawKey[0] == '+' || rawKey[0] == '-' || rawKey[0] == '!')
		{
			op = rawKey[0];
			key = rawKey[1..].Trim();
		}
		else
		{
			key = rawKey;
		}
		value = line[(sep + 1)..].Trim();
		return key.Length > 0;
	}

	private static void ApplySetOp(HashSet<string> target, char op, string value)
	{
		if (op == '!')
		{
			target.Clear();
			return;
		}
		if (value.Length == 0)
		{
			return;
		}
		if (op == '+')
		{
			target.Add(value);
		}
		else if (op == '-')
		{
			target.Remove(value);
		}
		else
		{
			target.Clear();
			target.Add(value);
		}
	}

	private static void ApplyListOp(List<string> target, char op, string value)
	{
		if (op == '!')
		{
			target.Clear();
			return;
		}
		if (value.Length == 0)
		{
			return;
		}
		if (op == '+')
		{
			if (!target.Exists(item => string.Equals(item, value, StringComparison.OrdinalIgnoreCase)))
			{
				target.Add(value);
			}
		}
		else if (op == '-')
		{
			target.RemoveAll(item => string.Equals(item, value, StringComparison.OrdinalIgnoreCase));
		}
		else
		{
			target.Clear();
			target.Add(value);
		}
	}

	private static bool ParseBool(string value)
	{
		return value.Equals("true", StringComparison.OrdinalIgnoreCase)
			|| value.Equals("1", StringComparison.OrdinalIgnoreCase)
			|| value.Equals("yes", StringComparison.OrdinalIgnoreCase);
	}
}
