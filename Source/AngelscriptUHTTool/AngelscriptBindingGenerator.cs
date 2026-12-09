using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.Json;
using EpicGames.Core;
using EpicGames.UHT.Types;
using EpicGames.UHT.Utils;

namespace AngelscriptUHTTool;

internal static class AngelscriptBindingGenerator
{
	private const int ToolTimeoutMs = 180_000;

	private static readonly JsonSerializerOptions JsonOptions = new()
	{
		WriteIndented = true,
	};

	private sealed record UhtStructManifestItem(string Name, string UnrealPath, bool NoExport);

	private sealed class UhtGlobalManifest
	{
		public List<UhtStructManifestItem> Structs { get; } = [];
		public List<string> UClasses { get; } = [];
		public List<string> BlueprintEvents { get; } = [];
	}

	internal static int Generate(IUhtExportFactory factory)
	{
		AngelscriptBindingConfigData config = AngelscriptBindingConfig.Load(factory);
		HashSet<string> activeGeneratedPaths = new(StringComparer.OrdinalIgnoreCase);
		List<AngelscriptModuleGenerationStat> moduleStats = [];
		List<string> generatedModuleNames = [];

		UhtModule? runtimeModule = AngelscriptBindingConfig.FindRuntimeModule(factory);
		if (config.BindingMode == AngelscriptBindingMode.Reflection)
		{
			if (runtimeModule != null && !string.IsNullOrEmpty(runtimeModule.Module.OutputDirectory))
			{
				string monolithicPath = Path.Combine(runtimeModule.Module.OutputDirectory, "AS_Binding_MonolithicRegistry.gen.cpp");
				string monolithicSource = BuildMonolithicRegistrySource(generatedModuleNames);
				factory.CommitOutput(monolithicPath, monolithicSource);
				activeGeneratedPaths.Add(monolithicPath);
			}
			int deletedInReflection = AngelscriptBindingCleanup.DeleteStaleOutputs(factory, activeGeneratedPaths);
			if (runtimeModule != null)
			{
				AngelscriptBindingDiagnostics.WriteStatistics(factory, runtimeModule, config.BindingMode, moduleStats, deletedInReflection);
			}
			return 0;
		}

		string manifestTargetName = factory.Session.Manifest?.TargetName ?? string.Empty;
		bool hasEditorModule = factory.Session.Modules.Any(m =>
			string.Equals(m.ShortName, "UnrealEd", StringComparison.OrdinalIgnoreCase)
			|| m.Module.ModuleType == UHTModuleType.EngineEditor
			|| m.Module.ModuleType == UHTModuleType.GameEditor);
		bool hasWithEditorDefine = runtimeModule != null
			&& runtimeModule.Module.TryGetDefine("WITH_EDITOR", out int withEditorVal)
			&& withEditorVal != 0;
		bool isEditorTarget = hasEditorModule
			|| hasWithEditorDefine
			|| manifestTargetName.EndsWith("Editor", StringComparison.OrdinalIgnoreCase);
		string engineRoot = ResolveEngineRoot(factory);
		bool isEngineInstalled = !string.IsNullOrEmpty(engineRoot)
			&& File.Exists(Path.Combine(engineRoot, "Engine", "Build", "InstalledBuild.txt"));
		string buildConfiguration = ResolveBuildConfiguration(factory, runtimeModule);
		string targetKey = BuildTargetKey(factory, runtimeModule, buildConfiguration);
		string? toolExePath = ResolveBindToolExe(config);
		if (!string.IsNullOrEmpty(toolExePath) && File.Exists(toolExePath))
		{
			factory.AddExternalDependency(Path.GetFullPath(toolExePath));
		}
		string cacheBaseDir = ResolveCacheBaseDir(config, runtimeModule, targetKey);
		string? abiHeaderPath = !string.IsNullOrEmpty(config.PluginDirectory)
			? Path.Combine(config.PluginDirectory, "Source", "AngelscriptRuntime", "Binds", "AngelscriptModuleBindingABI.h").Replace('\\', '/')
			: null;

		UhtGlobalManifest globalManifest = CollectGlobalUhtManifest(factory);

		foreach (UhtModule module in factory.Session.Modules)
		{
			if (!config.BindingModules.Contains(module.ShortName))
			{
				continue;
			}

			AngelscriptModuleBindingRules rules = config.GetOrCreateModuleRules(module.ShortName);
			string policyName = rules.Policy.ToString();
			string scopeName = rules.TargetScope.ToString();

			// 1. Skip EditorOnly modules on non-Editor targets
			if (rules.TargetScope == AngelscriptModuleTargetScope.EditorOnly && !isEditorTarget)
			{
				moduleStats.Add(new AngelscriptModuleGenerationStat(
					module.ShortName, "skipped-editor-only", policyName, scopeName, "Omitted on non-Editor target"));
				continue;
			}

			// 2. Installed Build read-only engine module detection -> explicit Warning & fallback to Reflection
			if (isEngineInstalled && module.IsPartOfEngine && !module.Module.SaveExportedHeaders)
			{
				Console.WriteLine(
					"Warning: [AngelscriptUHTTool] Skipping read-only Installed Build engine module '{0}'; falling back to Reflection bindings for this module.",
					module.ShortName);
				moduleStats.Add(new AngelscriptModuleGenerationStat(
					module.ShortName, "skipped-installed-build-readonly", policyName, scopeName,
					"Read-only Installed Build engine module; falling back to Reflection"));
				continue;
			}

			string outputDir = module.Module.OutputDirectory;
			if (string.IsNullOrEmpty(outputDir))
			{
				moduleStats.Add(new AngelscriptModuleGenerationStat(
					module.ShortName, "skipped-no-output-dir", policyName, scopeName, "Module has no UHT output directory"));
				continue;
			}

			List<string> headers = CollectModuleHeaders(module, rules);
			if (headers.Count == 0)
			{
				moduleStats.Add(new AngelscriptModuleGenerationStat(
					module.ShortName, "skipped-no-headers", policyName, scopeName, "No matching headers discovered"));
				continue;
			}

			string modCacheDir = Path.Combine(cacheBaseDir, module.ShortName);
			string generatedCacheOutDir = Path.Combine(modCacheDir, "out");
			string cachedGenCpp = Path.Combine(generatedCacheOutDir, $"AS_Binding_{module.ShortName}.gen.cpp");
			string targetGenCpp = Path.GetFullPath(Path.Combine(outputDir, $"AS_Binding_{module.ShortName}.gen.cpp"));

			string status = "skipped";
			string? detail = null;

			if (config.AutoRefreshBindings && !string.IsNullOrEmpty(toolExePath) && File.Exists(toolExePath))
			{
				TryFindUbtRspAndDefinitions(factory, module, buildConfiguration, out string? rspPath, out string? defsPath, out string? rspBaseDir);
				if (!string.IsNullOrEmpty(rspPath) && File.Exists(rspPath))
				{
					Directory.CreateDirectory(modCacheDir);
					Directory.CreateDirectory(generatedCacheOutDir);

					string headerListPath = Path.Combine(modCacheDir, "headers.txt");
					string rulesJsonPath = Path.Combine(modCacheDir, "rules.json");
					string fpCachePath = Path.Combine(modCacheDir, "fingerprint.blake3");
					string modStatsPath = Path.Combine(modCacheDir, "stats.json");

					File.WriteAllLines(headerListPath, headers, new UTF8Encoding(false));
					WriteModuleRulesJson(rulesJsonPath, config, rules, isEditorTarget, globalManifest);

					(bool ok, bool cacheHit, string runDetail) = RunBindTool(
						toolExePath,
						engineRoot,
						module,
						targetKey,
						abiHeaderPath,
						headerListPath,
						rulesJsonPath,
						generatedCacheOutDir,
						modStatsPath,
						fpCachePath,
						rspPath,
						defsPath,
						rspBaseDir);

					if (ok && File.Exists(cachedGenCpp))
					{
						status = cacheHit ? "cache-hit" : "refreshed";
						detail = runDetail;
					}
					else if (File.Exists(cachedGenCpp))
					{
						status = "prebuilt-fallback";
						detail = $"Tool failed ({runDetail}); reused cached output";
					}
					else
					{
						Console.WriteLine(
							"Warning: [AngelscriptUHTTool] Binding generation skipped for module '{0}': {1}",
							module.ShortName, runDetail);
						status = "skipped-tool-error";
						detail = runDetail;
					}
				}
				else if (File.Exists(cachedGenCpp))
				{
					status = "prebuilt-fallback";
					detail = "UBT .Shared.rsp not yet available; reused cached output";
				}
				else
				{
					status = "skipped-awaiting-rsp";
					detail = "UBT .Shared.rsp not yet generated for this target; falling back to Reflection until next build";
				}
			}
			else if (File.Exists(cachedGenCpp))
			{
				status = "prebuilt-fallback";
				detail = config.AutoRefreshBindings ? "Helper executable not found; reused cached output" : "AutoRefresh disabled; reused cached output";
			}
			else
			{
				status = "skipped-no-tool";
				detail = "Helper executable unavailable and no cached output present";
			}

			if (File.Exists(cachedGenCpp)
				&& (status == "refreshed" || status == "cache-hit" || status == "prebuilt-fallback"))
			{
				string generatedContent = File.ReadAllText(cachedGenCpp, Encoding.UTF8);
				factory.CommitOutput(targetGenCpp, generatedContent);
				activeGeneratedPaths.Add(targetGenCpp);
				generatedModuleNames.Add(module.ShortName);
			}

			moduleStats.Add(new AngelscriptModuleGenerationStat(module.ShortName, status, policyName, scopeName, detail));
		}

		// 3. Commit monolithic static registry in AngelscriptRuntime (compiled only when IS_MONOLITHIC=1)
		if (runtimeModule != null && !string.IsNullOrEmpty(runtimeModule.Module.OutputDirectory))
		{
			string registryPath = Path.GetFullPath(Path.Combine(runtimeModule.Module.OutputDirectory, "AS_Binding_MonolithicRegistry.gen.cpp"));
			string registrySource = BuildMonolithicRegistrySource(generatedModuleNames);
			factory.CommitOutput(registryPath, registrySource);
			activeGeneratedPaths.Add(registryPath);
		}

		int deletedStaleCount = AngelscriptBindingCleanup.DeleteStaleOutputs(factory, activeGeneratedPaths);

		if (runtimeModule != null)
		{
			AngelscriptBindingDiagnostics.WriteStatistics(factory, runtimeModule, config.BindingMode, moduleStats, deletedStaleCount);
		}

		return activeGeneratedPaths.Count;
	}

	private static UhtGlobalManifest CollectGlobalUhtManifest(IUhtExportFactory factory)
	{
		UhtGlobalManifest manifest = new();
		HashSet<string> seenStructs = new(StringComparer.Ordinal);
		HashSet<string> seenClasses = new(StringComparer.Ordinal);
		HashSet<string> seenBpEvents = new(StringComparer.Ordinal);

		foreach (UhtModule mod in factory.Session.Modules)
		{
			foreach (UhtHeaderFile header in mod.Headers)
			{
				CollectTypesRecursive(mod, header, header.Children, manifest, seenStructs, seenClasses, seenBpEvents);
			}
		}

		manifest.UClasses.Sort(StringComparer.Ordinal);
		manifest.BlueprintEvents.Sort(StringComparer.Ordinal);
		return manifest;
	}

	private static void CollectTypesRecursive(
		UhtModule mod,
		UhtHeaderFile header,
		IReadOnlyList<UhtType> children,
		UhtGlobalManifest manifest,
		HashSet<string> seenStructs,
		HashSet<string> seenClasses,
		HashSet<string> seenBpEvents)
	{
		foreach (UhtType child in children)
		{
			if (child is UhtScriptStruct scriptStruct)
			{
				string name = scriptStruct.SourceName;
				if (!string.IsNullOrEmpty(name) && seenStructs.Add(name))
				{
					bool isNoExport = scriptStruct.ScriptStructFlags.HasAnyFlags(EStructFlags.NoExport)
						|| header.IsNoExportTypes;
					string unrealPath = $"/Script/{mod.ShortName}.{scriptStruct.EngineName}";
					manifest.Structs.Add(new UhtStructManifestItem(name, unrealPath, isNoExport));
				}
			}
			else if (child is UhtClass uhtClass)
			{
				string className = uhtClass.SourceName;
				if (!string.IsNullOrEmpty(className) && seenClasses.Add(className))
				{
					manifest.UClasses.Add(className);
				}

				foreach (UhtType member in uhtClass.Children)
				{
					if (member is UhtFunction fn
						&& fn.FunctionFlags.HasAnyFlags(EFunctionFlags.BlueprintEvent | EFunctionFlags.Net))
					{
						string qual = $"{className}::{fn.SourceName}";
						if (seenBpEvents.Add(qual))
						{
							manifest.BlueprintEvents.Add(qual);
						}
					}
				}
			}
		}
	}

	private static List<string> CollectModuleHeaders(UhtModule module, AngelscriptModuleBindingRules rules)
	{
		HashSet<string> unique = new(StringComparer.OrdinalIgnoreCase);
		List<string> result = [];

		void AddIfExists(string path)
		{
			if (string.IsNullOrWhiteSpace(path))
			{
				return;
			}
			string full = Path.GetFullPath(path);
			if (File.Exists(full) && unique.Add(full))
			{
				result.Add(full.Replace('\\', '/'));
			}
		}

		foreach (string h in module.Module.ClassesHeaders)
		{
			AddIfExists(h);
		}
		foreach (string h in module.Module.PublicHeaders)
		{
			AddIfExists(h);
		}
		foreach (string h in module.Module.InternalHeaders)
		{
			AddIfExists(h);
		}

		// Config-driven header discovery for pure-C++ Whitelist modules (e.g. Core) that have no UHT headers
		if (rules.Policy == AngelscriptModuleBindingPolicy.Whitelist
			&& rules.IncludeHeaders.Count > 0
			&& !string.IsNullOrEmpty(module.Module.BaseDirectory)
			&& Directory.Exists(module.Module.BaseDirectory))
		{
			string[] subDirs = ["Public", "Classes", "Internal"];
			foreach (string subDir in subDirs)
			{
				string root = Path.Combine(module.Module.BaseDirectory, subDir);
				if (!Directory.Exists(root))
				{
					continue;
				}
				foreach (string headerPath in Directory.EnumerateFiles(root, "*.h", SearchOption.AllDirectories))
				{
					string relFromBase = Path.GetRelativePath(module.Module.BaseDirectory, headerPath).Replace('\\', '/');
					string relFromSub = Path.GetRelativePath(root, headerPath).Replace('\\', '/');
					foreach (string pattern in rules.IncludeHeaders)
					{
						string normPat = pattern.Replace('\\', '/');
						if (WildcardMatch(relFromBase, normPat) || WildcardMatch(relFromSub, normPat))
						{
							AddIfExists(headerPath);
							break;
						}
					}
				}
			}
		}

		result.Sort(StringComparer.Ordinal);
		return result;
	}

	private static void WriteModuleRulesJson(
		string rulesJsonPath,
		AngelscriptBindingConfigData config,
		AngelscriptModuleBindingRules rules,
		bool isEditorTarget,
		UhtGlobalManifest globalManifest)
	{
		List<string> mergedExcludeHeaders = MergeLists(config.GlobalExcludeHeaders, rules.ExcludeHeaders);
		List<string> mergedExcludeTypes = MergeLists(config.GlobalExcludeTypes, rules.ExcludeTypes);
		List<string> mergedExcludeFuncs = MergeLists(config.GlobalExcludeFunctions, rules.ExcludeFunctions);
		List<string> mergedExcludeFields = MergeLists(config.GlobalExcludeFields, rules.ExcludeFields);
		List<string> mergedExcludeGlobals = MergeLists(config.GlobalExcludeGlobals, rules.ExcludeGlobals);

		List<string> handBoundValueTypes = config.HandBoundValueTypes
			.OrderBy(static name => name, StringComparer.Ordinal)
			.ToList();

		HashSet<string> knownExternalSet = new(config.HandBoundValueTypes, StringComparer.Ordinal);
		foreach (AngelscriptModuleBindingRules modRule in config.ModuleRules.Values)
		{
			foreach (string incType in modRule.IncludeTypes)
			{
				if (!string.IsNullOrWhiteSpace(incType) && !incType.Contains('*') && !incType.Contains('?'))
				{
					knownExternalSet.Add(incType);
				}
			}
		}
		foreach (UhtStructManifestItem structItem in globalManifest.Structs)
		{
			if (!string.IsNullOrWhiteSpace(structItem.Name))
			{
				knownExternalSet.Add(structItem.Name);
			}
		}
		List<string> knownExternalValueTypes = knownExternalSet
			.OrderBy(static name => name, StringComparer.Ordinal)
			.ToList();

		var payload = new
		{
			Module = rules.ModuleName,
			Policy = rules.Policy.ToString(),
			TargetScope = rules.TargetScope.ToString(),
			MemberAccess = rules.MemberAccess.ToString(),
			AllowPrivate = rules.AllowPrivate,
			IsEditorTarget = isEditorTarget,
			EnableOperatorBindings = config.EnableOperatorBindings,
			IncludeHeaders = rules.IncludeHeaders,
			ExcludeHeaders = mergedExcludeHeaders,
			IncludeTypes = rules.IncludeTypes,
			ExcludeTypes = mergedExcludeTypes,
			IncludeFunctions = rules.IncludeFunctions,
			ExcludeFunctions = mergedExcludeFuncs,
			IncludeFields = rules.IncludeFields,
			ExcludeFields = mergedExcludeFields,
			IncludeGlobals = rules.IncludeGlobals,
			ExcludeGlobals = mergedExcludeGlobals,
			UScriptStructs = globalManifest.Structs,
			UClasses = globalManifest.UClasses,
			BlueprintEvents = globalManifest.BlueprintEvents,
			KnownExternalValueTypes = knownExternalValueTypes,
			HandBoundValueTypes = handBoundValueTypes,
		};

		string json = JsonSerializer.Serialize(payload, JsonOptions);
		File.WriteAllText(rulesJsonPath, json, new UTF8Encoding(false));
	}

	private static List<string> MergeLists(List<string> globalList, List<string> moduleList)
	{
		List<string> merged = new(globalList.Count + moduleList.Count);
		HashSet<string> seen = new(StringComparer.OrdinalIgnoreCase);
		foreach (string item in globalList)
		{
			if (seen.Add(item))
			{
				merged.Add(item);
			}
		}
		foreach (string item in moduleList)
		{
			if (seen.Add(item))
			{
				merged.Add(item);
			}
		}
		return merged;
	}

	private static (bool Ok, bool CacheHit, string Detail) RunBindTool(
		string toolExePath,
		string engineRoot,
		UhtModule module,
		string targetKey,
		string? abiHeaderPath,
		string headerListPath,
		string rulesJsonPath,
		string outDir,
		string outStatsPath,
		string cacheFilePath,
		string rspPath,
		string? defsPath,
		string? rspBaseDir)
	{
		ProcessStartInfo psi = new()
		{
			FileName = toolExePath,
			UseShellExecute = false,
			RedirectStandardOutput = true,
			RedirectStandardError = true,
			CreateNoWindow = true,
		};

		psi.ArgumentList.Add("--module");
		psi.ArgumentList.Add(module.ShortName);
		psi.ArgumentList.Add("--header-list");
		psi.ArgumentList.Add(headerListPath);
		psi.ArgumentList.Add("--rules-file");
		psi.ArgumentList.Add(rulesJsonPath);
		psi.ArgumentList.Add("--target-key");
		psi.ArgumentList.Add(targetKey);
		if (!string.IsNullOrEmpty(abiHeaderPath) && File.Exists(abiHeaderPath))
		{
			psi.ArgumentList.Add("--abi-header");
			psi.ArgumentList.Add(abiHeaderPath);
		}
		psi.ArgumentList.Add("--out-dir");
		psi.ArgumentList.Add(outDir);
		psi.ArgumentList.Add("--out-stats");
		psi.ArgumentList.Add(outStatsPath);
		psi.ArgumentList.Add("--cache-file");
		psi.ArgumentList.Add(cacheFilePath);
		psi.ArgumentList.Add("--rsp");
		psi.ArgumentList.Add(rspPath);

		if (!string.IsNullOrEmpty(defsPath) && File.Exists(defsPath))
		{
			psi.ArgumentList.Add("--definitions");
			psi.ArgumentList.Add(defsPath);
		}
		if (!string.IsNullOrEmpty(rspBaseDir))
		{
			psi.ArgumentList.Add("--base-dir");
			psi.ArgumentList.Add(rspBaseDir);
		}

		// Ensure Engine/Binaries/Win64 is on PATH so runtime support DLLs (e.g. tbbmalloc.dll) resolve cleanly
		if (!string.IsNullOrEmpty(engineRoot))
		{
			string engineBin = Path.Combine(engineRoot, "Engine", "Binaries", "Win64");
			if (Directory.Exists(engineBin))
			{
				string prevPath = Environment.GetEnvironmentVariable("PATH") ?? string.Empty;
				psi.Environment["PATH"] = $"{engineBin}{Path.PathSeparator}{prevPath}";
			}
		}

		try
		{
			using Process? proc = Process.Start(psi);
			if (proc == null)
			{
				return (false, false, "Failed to start helper process");
			}

			StringBuilder stdout = new();
			StringBuilder stderr = new();
			proc.OutputDataReceived += (_, e) => { if (e.Data != null) stdout.AppendLine(e.Data); };
			proc.ErrorDataReceived += (_, e) => { if (e.Data != null) stderr.AppendLine(e.Data); };
			proc.BeginOutputReadLine();
			proc.BeginErrorReadLine();

			if (!proc.WaitForExit(ToolTimeoutMs))
			{
				try { proc.Kill(entireProcessTree: true); } catch { }
				return (false, false, $"Timed out after {ToolTimeoutMs / 1000}s");
			}
			proc.WaitForExit();

			string outStr = stdout.ToString().Trim();
			string errStr = stderr.ToString().Trim();
			if (proc.ExitCode != 0)
			{
				string msg = string.IsNullOrEmpty(errStr) ? outStr : errStr;
				return (false, false, $"ExitCode={proc.ExitCode}: {msg}");
			}

			bool cacheHit = outStr.Contains("Cache hit", StringComparison.OrdinalIgnoreCase);
			return (true, cacheHit, outStr);
		}
		catch (Exception ex)
		{
			return (false, false, ex.Message);
		}
	}

	private static string SanitizeIdentifier(string value)
	{
		StringBuilder sb = new(value.Length);
		foreach (char c in value)
		{
			sb.Append(char.IsLetterOrDigit(c) || c == '_' ? c : '_');
		}
		return sb.ToString();
	}

	private static string BuildMonolithicRegistrySource(List<string> generatedModuleNames)
	{
		StringBuilder sb = new();
		sb.AppendLine("// Auto-generated by AngelscriptUHTTool -- DO NOT EDIT");
		sb.AppendLine("#include \"Binds/AngelscriptModuleBindingABI.h\"");
		sb.AppendLine();
		sb.AppendLine("#if IS_MONOLITHIC");

		List<string> sorted = [.. generatedModuleNames];
		sorted.Sort(StringComparer.Ordinal);
		foreach (string modName in sorted)
		{
			string symName = SanitizeIdentifier(modName);
			sb.AppendLine($"extern \"C\" const AngelscriptBindingABI::FModuleBindingTable* Angelscript_GetModuleBinding_{symName}();");
		}

		sb.AppendLine();
		sb.AppendLine("extern \"C\" void Angelscript_RegisterAllGeneratedMonolithicModuleBindings()");
		sb.AppendLine("{");
		foreach (string modName in sorted)
		{
			string symName = SanitizeIdentifier(modName);
			sb.AppendLine($"\tAngelscript_RegisterMonolithicModuleBindingTable(Angelscript_GetModuleBinding_{symName}());");
		}
		sb.AppendLine("}");
		sb.AppendLine("#endif // IS_MONOLITHIC");
		return sb.ToString();
	}

	private static void TryFindUbtRspAndDefinitions(
		IUhtExportFactory factory,
		UhtModule module,
		string buildConfiguration,
		out string? rspPath,
		out string? defsPath,
		out string? baseDir)
	{
		rspPath = null;
		defsPath = null;
		baseDir = null;

		string outputDir = module.Module.OutputDirectory;
		if (string.IsNullOrEmpty(outputDir))
		{
			return;
		}

		// Derive Intermediate/Build/<Platform> from .../Intermediate/Build/<Platform>/<Target>/Inc/<Mod>/UHT
		DirectoryInfo? dir = new(outputDir);
		DirectoryInfo? incDir = null;
		while (dir != null)
		{
			if (string.Equals(dir.Name, "Inc", StringComparison.OrdinalIgnoreCase))
			{
				incDir = dir;
				break;
			}
			dir = dir.Parent;
		}
		if (incDir?.Parent?.Parent == null)
		{
			return;
		}

		string targetName = incDir.Parent.Name;
		DirectoryInfo platformBuildDir = incDir.Parent.Parent;
		string engineRoot = ResolveEngineRoot(factory);
		baseDir = string.IsNullOrEmpty(engineRoot) ? null : Path.Combine(engineRoot, "Engine", "Source");

		// Strictly match the active build configuration when known so Development and Shipping RSPs never cross-contaminate
		string[] archCandidates = ["x64", ""];
		string[] configCandidates = !string.IsNullOrEmpty(buildConfiguration) && !string.Equals(buildConfiguration, "UnknownConfig", StringComparison.Ordinal)
			? [buildConfiguration]
			: ["Development", "Shipping", "DebugGame", "Test"];
		foreach (string arch in archCandidates)
		{
			string targetRoot = string.IsNullOrEmpty(arch)
				? Path.Combine(platformBuildDir.FullName, targetName)
				: Path.Combine(platformBuildDir.FullName, arch, targetName);
			if (!Directory.Exists(targetRoot))
			{
				continue;
			}
			foreach (string cfg in configCandidates)
			{
				string modBuildDir = Path.Combine(targetRoot, cfg, module.ShortName);
				string candidateRsp = Path.Combine(modBuildDir, $"{module.ShortName}.Shared.rsp");
				if (File.Exists(candidateRsp))
				{
					rspPath = candidateRsp;
					string candidateDefs = Path.Combine(modBuildDir, "Definitions.h");
					if (File.Exists(candidateDefs))
					{
						defsPath = candidateDefs;
					}
					else
					{
						string altDefs = Path.Combine(modBuildDir, $"Definitions.{module.ShortName}.h");
						if (File.Exists(altDefs))
						{
							defsPath = altDefs;
						}
					}
					return;
				}
			}
		}
	}

	private static string ResolveBuildConfiguration(IUhtExportFactory factory, UhtModule? runtimeModule)
	{
		if (runtimeModule != null)
		{
			if (runtimeModule.Module.TryGetDefine("UE_BUILD_SHIPPING", out int ship) && ship != 0)
			{
				return "Shipping";
			}
			if (runtimeModule.Module.TryGetDefine("UE_BUILD_TEST", out int test) && test != 0)
			{
				return "Test";
			}
			if (runtimeModule.Module.TryGetDefine("UE_BUILD_DEBUG", out int dbg) && dbg != 0)
			{
				return "DebugGame";
			}
			if (runtimeModule.Module.TryGetDefine("UE_BUILD_DEVELOPMENT", out int dev) && dev != 0)
			{
				return "Development";
			}
		}

		List<string> probePaths =
		[
			factory.Session.Manifest?.ExternalDependenciesFile ?? string.Empty,
			.. Environment.GetCommandLineArgs(),
		];
		string[] knownConfigs = ["Shipping", "Development", "DebugGame", "Test", "Debug"];
		foreach (string probe in probePaths)
		{
			if (string.IsNullOrEmpty(probe))
			{
				continue;
			}
			string[] parts = probe.Split([Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar, '=', ' '], StringSplitOptions.RemoveEmptyEntries);
			foreach (string part in parts)
			{
				foreach (string known in knownConfigs)
				{
					if (string.Equals(part, known, StringComparison.OrdinalIgnoreCase))
					{
						return known;
					}
				}
			}
		}

		return "UnknownConfig";
	}

	private static string ResolveEngineRoot(IUhtExportFactory factory)
	{
		string? rootLocal = factory.Session.Manifest?.RootLocalPath;
		if (!string.IsNullOrEmpty(rootLocal))
		{
			return Path.GetFullPath(rootLocal);
		}
		return string.Empty;
	}

	private static string? ResolveBindToolExe(AngelscriptBindingConfigData config)
	{
		if (!string.IsNullOrEmpty(config.PluginDirectory))
		{
			string bundled = Path.Combine(config.PluginDirectory, "Tools", "ClangBindTool", "Win64", "AngelscriptClangBindTool.exe");
			if (File.Exists(bundled))
			{
				return bundled;
			}
		}
		if (!string.IsNullOrEmpty(config.ProjectDirectory))
		{
			string built = Path.Combine(config.ProjectDirectory, "Binaries", "Win64", "AngelscriptClangBindTool.exe");
			if (File.Exists(built))
			{
				return built;
			}
		}
		return null;
	}

	private static string BuildTargetKey(IUhtExportFactory factory, UhtModule? runtimeModule, string buildConfiguration)
	{
		string targetName = factory.Session.Manifest?.TargetName ?? "UnknownTarget";
		string platform = "Win64";
		if (runtimeModule != null && !string.IsNullOrEmpty(runtimeModule.Module.OutputDirectory))
		{
			string[] parts = runtimeModule.Module.OutputDirectory.Split(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);
			for (int i = 0; i + 1 < parts.Length; ++i)
			{
				if (string.Equals(parts[i], "Build", StringComparison.OrdinalIgnoreCase))
				{
					platform = parts[i + 1];
					break;
				}
			}
		}
		return $"{targetName}-{platform}-{buildConfiguration}";
	}

	private static string ResolveCacheBaseDir(AngelscriptBindingConfigData config, UhtModule? runtimeModule, string targetKey)
	{
		if (!string.IsNullOrEmpty(config.ProjectDirectory))
		{
			return Path.Combine(config.ProjectDirectory, "Intermediate", "AngelscriptBindingCache", targetKey);
		}
		if (runtimeModule != null && !string.IsNullOrEmpty(runtimeModule.Module.OutputDirectory))
		{
			return Path.Combine(runtimeModule.Module.OutputDirectory, "AngelscriptBindingCache", targetKey);
		}
		return Path.Combine(Path.GetTempPath(), "AngelscriptBindingCache", targetKey);
	}

	private static bool WildcardMatch(string text, string pattern)
	{
		int ti = 0;
		int pi = 0;
		int starIdx = -1;
		int matchIdx = 0;
		while (ti < text.Length)
		{
			if (pi < pattern.Length && (pattern[pi] == '?' || char.ToLowerInvariant(pattern[pi]) == char.ToLowerInvariant(text[ti])))
			{
				ti++;
				pi++;
			}
			else if (pi < pattern.Length && pattern[pi] == '*')
			{
				starIdx = pi++;
				matchIdx = ti;
			}
			else if (starIdx != -1)
			{
				pi = starIdx + 1;
				ti = ++matchIdx;
			}
			else
			{
				return false;
			}
		}
		while (pi < pattern.Length && pattern[pi] == '*')
		{
			pi++;
		}
		return pi == pattern.Length;
	}
}
