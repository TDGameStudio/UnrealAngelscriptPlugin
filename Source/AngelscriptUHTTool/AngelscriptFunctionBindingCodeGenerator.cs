using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using EpicGames.Core;
using EpicGames.UHT.Tables;
using EpicGames.UHT.Types;
using EpicGames.UHT.Utils;

namespace AngelscriptUHTTool;

internal static partial class AngelscriptFunctionBindingCodeGenerator
{
	private const int MaxBindingsPerNativeModuleFunctionAddressShard = 256;
	private const string LayoutVersionFileName = "native-module-function-binding-layout-version.txt";

	public static int Generate(IUhtExportFactory factory)
	{
		AngelscriptFunctionBindingModuleConfiguration supportedModules = LoadFunctionBindingModuleConfiguration(factory);
		HashSet<string> generatedPaths = new(StringComparer.OrdinalIgnoreCase);
		Dictionary<string, string> moduleOutputDirectories = factory.Session.Modules.ToDictionary(
			static module => module.ShortName,
			static module => module.Module.OutputDirectory,
			StringComparer.OrdinalIgnoreCase);
		List<AngelscriptFunctionBindingModuleStatistics> summaries = new();
		List<AngelscriptFunctionBindingDiagnosticRow> generatedDiagnostics = new();
		List<AngelscriptSkippedFunctionDiagnostic> skippedDiagnostics = new();
		int generatedFileCount = 0;

		string layoutVersion = string.Empty;
		if (supportedModules.FunctionBindingMethod == AngelscriptFunctionBindingMethod.NativeModuleFunctionAddress)
		{
			layoutVersion = LoadLayoutVersion(factory);
			if (TryEmitNativeModuleFunctionBindingBridgeProbe(factory, generatedPaths, layoutVersion))
			{
				generatedFileCount++;
			}
		}

		foreach (UhtModule module in factory.Session.Modules)
		{
			bool emitRuntimeLinked = supportedModules.FunctionBindingMethod == AngelscriptFunctionBindingMethod.NativeRuntimeLinked &&
				supportedModules.RuntimeLinkedModules.Contains(module.ShortName);
			bool emitNativeModuleFunctionAddress = supportedModules.FunctionBindingMethod == AngelscriptFunctionBindingMethod.NativeModuleFunctionAddress &&
				supportedModules.NativeModuleFunctionAddressModules.Contains(module.ShortName);
			if (!emitRuntimeLinked && !emitNativeModuleFunctionAddress)
			{
				continue;
			}

			AngelscriptFunctionBindingModuleStatistics? summary = GenerateModule(
				factory,
				module,
				supportedModules.EditorOnlyModules.Contains(module.ShortName),
				emitRuntimeLinked,
				emitNativeModuleFunctionAddress,
				layoutVersion,
				generatedPaths,
				generatedDiagnostics,
				skippedDiagnostics);
			if (summary != null)
			{
				summaries.Add(summary);
				generatedFileCount += summary.ShardCount;
			}
		}

		generatedFileCount += InjectPreGeneratedNativeBindingTables(factory, generatedPaths);

		DeleteStaleOutputs(factory, generatedPaths, moduleOutputDirectories);
		WriteStatistics(factory, supportedModules, summaries, generatedDiagnostics, skippedDiagnostics, generatedFileCount);
		WriteCoverageDiagnostics(summaries);
		return generatedFileCount;
	}

	private static AngelscriptFunctionBindingModuleStatistics? GenerateModule(
		IUhtExportFactory factory,
		UhtModule module,
		bool editorOnly,
		bool emitRuntimeLinked,
		bool emitNativeModuleFunctionAddress,
		string layoutVersion,
		HashSet<string> generatedPaths,
		List<AngelscriptFunctionBindingDiagnosticRow> generatedDiagnostics,
		List<AngelscriptSkippedFunctionDiagnostic> skippedDiagnostics)
	{
		if (emitRuntimeLinked && emitNativeModuleFunctionAddress)
		{
			throw new InvalidOperationException($"Function binding backend conflict for module '{module.ShortName}': Runtime-linked and NativeModuleFunctionAddress output cannot be emitted together.");
		}

		SortedSet<string> includes = new(StringComparer.Ordinal);
		List<AngelscriptGeneratedFunctionRegistration> generatedBindings = new();
		List<AngelscriptNativeModuleFunctionBinding> nativeModuleFunctionBindings = new();
		int analyzedFunctionCount = 0;
		int skippedFunctionStart = skippedDiagnostics.Count;

		CollectFunctionBindings(
			factory,
			module.ScriptPackage,
			module.ShortName,
			emitRuntimeLinked,
			emitNativeModuleFunctionAddress,
			includes,
			generatedBindings,
			nativeModuleFunctionBindings,
			skippedDiagnostics,
			ref analyzedFunctionCount);

		if (generatedBindings.Count == 0 && nativeModuleFunctionBindings.Count == 0)
		{
			return analyzedFunctionCount == 0
				? null
				: new AngelscriptFunctionBindingModuleStatistics(module.ShortName, editorOnly, analyzedFunctionCount, 0, 0, 0, skippedDiagnostics.Count - skippedFunctionStart, 0);
		}

		generatedBindings.Sort(static (left, right) =>
		{
			int classComparison = StringComparer.Ordinal.Compare(left.ClassName, right.ClassName);
			if (classComparison != 0)
			{
				return classComparison;
			}

			int functionComparison = StringComparer.Ordinal.Compare(left.FunctionName, right.FunctionName);
		return functionComparison != 0
				? functionComparison
				: StringComparer.Ordinal.Compare(left.FunctionBindingCategory, right.FunctionBindingCategory);
		});
		nativeModuleFunctionBindings.Sort(static (left, right) =>
		{
			int classComparison = StringComparer.Ordinal.Compare(left.ClassName, right.ClassName);
			if (classComparison != 0)
			{
				return classComparison;
			}

			int functionComparison = StringComparer.Ordinal.Compare(left.FunctionName, right.FunctionName);
		return functionComparison != 0 ? functionComparison : left.StableIndex.CompareTo(right.StableIndex);
		});

		int nativeRuntimeLinkedCount = generatedBindings.Count(static binding => binding.FunctionBindingCategory == "NativeRuntimeLinked");
		int reflectiveFallbackCount = generatedBindings.Count(static binding => binding.FunctionBindingCategory == "ReflectiveFallback");
		int nativeModuleFunctionAddressCount = nativeModuleFunctionBindings.Count;
		int shardCount = 0;

		if (emitRuntimeLinked && generatedBindings.Count > 0)
		{
			string outputPath = factory.MakePath($"AS_FunctionBinding_{module.ShortName}", ".gen.cpp");
			factory.CommitOutput(outputPath, BuildGeneratedFunctionBindingModule(module.ShortName, editorOnly, generatedBindings));
			generatedPaths.Add(outputPath);
			shardCount++;
			foreach (AngelscriptGeneratedFunctionRegistration binding in generatedBindings)
			{
				generatedDiagnostics.Add(new AngelscriptFunctionBindingDiagnosticRow(
					module.ShortName,
					editorOnly,
					binding.ClassName,
					binding.FunctionName,
					binding.FunctionBindingCategory,
					binding.FailureReason,
					binding.EraseMacro,
					Path.GetFileName(outputPath),
					1));
			}
		}

		int nativeModuleFunctionAddressShardCount = emitNativeModuleFunctionAddress ? GetNativeModuleFunctionAddressShardCount(nativeModuleFunctionBindings.Count) : 0;
		for (int shardIndex = 0; shardIndex < nativeModuleFunctionAddressShardCount; shardIndex++)
		{
			int startIndex = shardIndex * MaxBindingsPerNativeModuleFunctionAddressShard;
			int bindingCount = Math.Min(MaxBindingsPerNativeModuleFunctionAddressShard, nativeModuleFunctionBindings.Count - startIndex);
			string outputPath = Path.Combine(module.Module.OutputDirectory, $"AS_FunctionBinding_{module.ShortName}_NativeModuleFunctionAddress_{shardIndex:D3}.cpp");
			factory.CommitOutput(outputPath, BuildNativeModuleFunctionAddressShard(module.ShortName, nativeModuleFunctionBindings, startIndex, bindingCount, shardIndex, nativeModuleFunctionAddressShardCount, layoutVersion));
			generatedPaths.Add(outputPath);
			shardCount++;
			for (int bindingIndex = startIndex; bindingIndex < startIndex + bindingCount; bindingIndex++)
			{
				AngelscriptNativeModuleFunctionBinding binding = nativeModuleFunctionBindings[bindingIndex];
				generatedDiagnostics.Add(new AngelscriptFunctionBindingDiagnosticRow(
					module.ShortName,
					editorOnly,
					binding.ClassName,
					binding.FunctionName,
					"NativeModuleFunctionAddress",
					null,
					"ERASE_NO_FUNCTION()",
					Path.GetFileName(outputPath),
					shardIndex + 1));
			}
		}

		return new AngelscriptFunctionBindingModuleStatistics(
			module.ShortName,
			editorOnly,
			analyzedFunctionCount,
			nativeRuntimeLinkedCount,
			reflectiveFallbackCount,
			nativeModuleFunctionAddressCount,
			skippedDiagnostics.Count - skippedFunctionStart,
			shardCount);
	}

	private static int GetNativeModuleFunctionAddressShardCount(int bindingCount)
	{
		return bindingCount == 0 ? 0 : (bindingCount + MaxBindingsPerNativeModuleFunctionAddressShard - 1) / MaxBindingsPerNativeModuleFunctionAddressShard;
	}

	private static void CollectFunctionBindings(
		IUhtExportFactory factory,
		UhtType type,
		string moduleName,
		bool emitRuntimeLinked,
		bool emitNativeModuleFunctionAddress,
		SortedSet<string> includes,
		List<AngelscriptGeneratedFunctionRegistration> generatedBindings,
		List<AngelscriptNativeModuleFunctionBinding> nativeModuleFunctionBindings,
		List<AngelscriptSkippedFunctionDiagnostic> skippedDiagnostics,
		ref int analyzedFunctionCount)
	{
		if (type is UhtClass classObj)
		{
			foreach (UhtType child in classObj.Children)
			{
				if (child is not UhtFunction function || !ShouldGenerate(classObj, function))
				{
					continue;
				}

				analyzedFunctionCount++;
				string includePath = ResolveIncludePath(factory, classObj, includes);
				if (emitRuntimeLinked)
				{
					AngelscriptFunctionBindingAnalysisResult analysis = AnalyzeRuntimeLinkedFunction(moduleName, classObj, function);
					generatedBindings.Add(new AngelscriptGeneratedFunctionRegistration(
						classObj.SourceName,
						function.SourceName,
						includePath,
						analysis.Signature?.BuildEraseMacro() ?? "ERASE_NO_FUNCTION()",
						analysis.FunctionBindingCategory,
						EditorOnlyGuard: ResolveEditorOnlyGuard(function),
						FailureReason: analysis.FailureReason));
					continue;
				}

				if (!emitNativeModuleFunctionAddress)
				{
					continue;
				}
				if (classObj.ClassType is UhtClassType.Interface or UhtClassType.NativeInterface)
				{
					skippedDiagnostics.Add(new AngelscriptSkippedFunctionDiagnostic(
						moduleName,
						classObj.SourceName,
						function.SourceName,
						"interface-function"));
					continue;
				}

				AngelscriptFunctionBindingAnalysisResult targetAnalysis = AnalyzeNativeModuleFunctionAddress(
					factory,
					moduleName,
					classObj,
					function,
					includePath,
					nativeModuleFunctionBindings.Count,
					includes);
				if (targetAnalysis.NativeModuleFunctionBinding != null)
				{
					nativeModuleFunctionBindings.Add(targetAnalysis.NativeModuleFunctionBinding);
				}
				else
				{
					skippedDiagnostics.Add(new AngelscriptSkippedFunctionDiagnostic(
						moduleName,
						classObj.SourceName,
						function.SourceName,
						targetAnalysis.FailureReason ?? "native-module-function-address-unsupported"));
				}
			}
		}

		foreach (UhtType child in type.Children)
		{
			CollectFunctionBindings(factory, child, moduleName, emitRuntimeLinked, emitNativeModuleFunctionAddress, includes, generatedBindings, nativeModuleFunctionBindings, skippedDiagnostics, ref analyzedFunctionCount);
		}
	}

	private static string ResolveIncludePath(IUhtExportFactory factory, UhtClass classObj, SortedSet<string> includes)
	{
		if (classObj.HeaderFile == null)
		{
			return string.Empty;
		}

		factory.AddExternalDependency(classObj.HeaderFile.FilePath);
		string includePath = factory.GetModuleShortestIncludePath(classObj.HeaderFile.Module, classObj.HeaderFile.FilePath).Replace('\\', '/');
		includes.Add(includePath);
		return includePath;
	}

	private static AngelscriptFunctionBindingAnalysisResult AnalyzeRuntimeLinkedFunction(string moduleName, UhtClass classObj, UhtFunction function)
	{
		string? policyFallbackReason = AngelscriptFunctionBindingPolicy.GetRuntimeFallbackReason(classObj, function);
		if (policyFallbackReason != null)
		{
			return new AngelscriptFunctionBindingAnalysisResult(moduleName, classObj.SourceName, function.SourceName, "ReflectiveFallback", policyFallbackReason, null, null);
		}

		if (AngelscriptFunctionSignatureBuilder.TryBuild(classObj, function, out AngelscriptFunctionSignature? signature, out string? failureReason))
		{
			return new AngelscriptFunctionBindingAnalysisResult(moduleName, classObj.SourceName, function.SourceName, "NativeRuntimeLinked", null, signature, null);
		}

		return new AngelscriptFunctionBindingAnalysisResult(moduleName, classObj.SourceName, function.SourceName, "ReflectiveFallback", failureReason ?? "signature-unresolved", null, null);
	}

	private static AngelscriptFunctionBindingAnalysisResult AnalyzeNativeModuleFunctionAddress(
		IUhtExportFactory factory,
		string moduleName,
		UhtClass classObj,
		UhtFunction function,
		string includePath,
		int stableIndex,
		SortedSet<string> includes)
	{
		if (AngelscriptFunctionBindingPolicy.IsRpcNetFunction(function))
		{
			return new AngelscriptFunctionBindingAnalysisResult(moduleName, classObj.SourceName, function.SourceName, "", "rpc-net-function", null, null);
		}

		if (!AngelscriptHeaderSignatureResolver.TryBuildNativeModuleFunctionSignature(classObj, function, out AngelscriptFunctionSignature? signature, out string? signatureFailureReason))
		{
			return new AngelscriptFunctionBindingAnalysisResult(moduleName, classObj.SourceName, function.SourceName, "", signatureFailureReason ?? "signature-unresolved", null, null);
		}

		if (!AngelscriptFunctionBindingPolicy.IsSafeNativeModuleFunctionAddressSignature(signature!, classObj, function))
		{
			return new AngelscriptFunctionBindingAnalysisResult(moduleName, classObj.SourceName, function.SourceName, "", AngelscriptFunctionBindingPolicy.ClassifyUnsupportedNativeModuleFunctionBindingSignature(signature!, classObj, function), signature, null);
		}

		if (includePath.Length == 0)
		{
			return new AngelscriptFunctionBindingAnalysisResult(moduleName, classObj.SourceName, function.SourceName, "", "target-include-missing", signature, null);
		}

		SortedSet<string> bindingIncludes = new(StringComparer.Ordinal) { includePath };
		if (!TryCollectReferencedIncludes(factory, signature!, function, bindingIncludes, out string? includeFailureReason))
		{
			return new AngelscriptFunctionBindingAnalysisResult(moduleName, classObj.SourceName, function.SourceName, "", includeFailureReason, signature, null);
		}

		foreach (string bindingInclude in bindingIncludes)
		{
			includes.Add(bindingInclude);
		}

		AngelscriptNativeModuleFunctionBinding binding = new(
			moduleName,
			classObj.SourceName,
			function.SourceName,
			includePath,
			bindingIncludes.ToArray(),
			signature!.ReturnType,
			signature.ParameterTypes,
			signature.IsStatic,
			signature.IsConst,
			AngelscriptFunctionBindingPolicy.HasOutParams(function),
			AngelscriptFunctionBindingPolicy.HasWorldContext(function),
			AngelscriptFunctionBindingPolicy.HasReturnReference(signature, function),
			stableIndex);
		return new AngelscriptFunctionBindingAnalysisResult(moduleName, classObj.SourceName, function.SourceName, "NativeModuleFunctionAddress", null, signature, binding);
	}

	internal static AngelscriptFunctionBindingModuleConfiguration LoadFunctionBindingModuleConfiguration(IUhtExportFactory factory)
	{
		string runtimeBuildCsPath = AngelscriptFunctionBindingConfigurationResolver.ResolveRuntimeBuildCsPath(factory);
		factory.AddExternalDependency(runtimeBuildCsPath);
		BindingSettings settings = ReadBindingSettings(factory, runtimeBuildCsPath);
		HashSet<string> editorOnlyModules = new(StringComparer.OrdinalIgnoreCase) { "UMGEditor", "UnrealEd" };
		HashSet<string> configuredModules = settings.Settings.FunctionBindingMethod switch
		{
			AngelscriptFunctionBindingMethod.NativeRuntimeLinked => settings.Settings.NativeRuntimeLinkedModules,
			AngelscriptFunctionBindingMethod.NativeModuleFunctionAddress => settings.Settings.NativeModuleFunctionAddressModules,
			_ => new HashSet<string>(StringComparer.OrdinalIgnoreCase),
		};
		List<string> configuredModuleMisses = configuredModules
			.Where(moduleName => !factory.Session.Modules.Any(module => module.ShortName.Equals(moduleName, StringComparison.OrdinalIgnoreCase)))
			.OrderBy(static moduleName => moduleName, StringComparer.OrdinalIgnoreCase)
			.ToList();
		int configuredMissCount = configuredModuleMisses.Count;
		if (configuredModuleMisses.Count > 0)
		{
			Console.WriteLine("Warning: AngelscriptUHTTool configured function binding modules absent from the current UHT session: {0}.", string.Join(", ", configuredModuleMisses));
		}
		return new AngelscriptFunctionBindingModuleConfiguration(settings.Settings.FunctionBindingMethod, settings.Settings.NativeRuntimeLinkedModules, settings.Settings.NativeModuleFunctionAddressModules, editorOnlyModules, settings.CompileOptionsPath, settings.EngineDistribution, configuredMissCount, configuredModuleMisses);
	}

	private sealed record BindingSettings(
		AngelscriptFunctionBindingSettings Settings,
		string CompileOptionsPath,
		string EngineDistribution);

	private static BindingSettings ReadBindingSettings(IUhtExportFactory factory, string runtimeBuildCsPath)
	{
		foreach (string candidate in AngelscriptFunctionBindingConfigurationResolver.EnumerateCompileOptionsCandidates(runtimeBuildCsPath))
		{
			if (!File.Exists(candidate))
			{
				continue;
			}

			factory.AddExternalDependency(candidate);
			AngelscriptFunctionBindingSettings settings = AngelscriptFunctionBindingConfiguration.ReadFile(candidate);

			string? engineDirectory = AngelscriptFunctionBindingConfigurationResolver.ResolveEngineDirectory(factory);
			string engineDistribution = AngelscriptFunctionBindingConfigurationResolver.ClassifyEngineDistribution(engineDirectory);
			if (settings.FunctionBindingMethod == AngelscriptFunctionBindingMethod.NativeModuleFunctionAddress && !engineDistribution.Equals("source", StringComparison.OrdinalIgnoreCase))
			{
				throw new InvalidOperationException($"NativeModuleFunctionAddress compilation requires a source engine. Engine '{engineDirectory ?? "<unknown>"}' is classified as {engineDistribution}.");
			}
			return new BindingSettings(settings, candidate, engineDistribution);
		}

		return new BindingSettings(new AngelscriptFunctionBindingSettings(
			AngelscriptFunctionBindingMethod.NativeRuntimeLinked,
			new HashSet<string>(StringComparer.OrdinalIgnoreCase),
			new HashSet<string>(StringComparer.OrdinalIgnoreCase),
			new HashSet<string>(StringComparer.OrdinalIgnoreCase)), string.Empty, AngelscriptFunctionBindingConfigurationResolver.ClassifyEngineDistribution(AngelscriptFunctionBindingConfigurationResolver.ResolveEngineDirectory(factory)));
	}

	private static int InjectPreGeneratedNativeBindingTables(IUhtExportFactory factory, HashSet<string> generatedPaths)
	{
		string runtimeBuildCsPath = AngelscriptFunctionBindingConfigurationResolver.ResolveRuntimeBuildCsPath(factory);
		DirectoryInfo? sourceDir = Directory.GetParent(Path.GetDirectoryName(runtimeBuildCsPath)!);
		DirectoryInfo? pluginRoot = sourceDir?.Parent;
		if (pluginRoot == null)
		{
			return 0;
		}
		DirectoryInfo? pluginsDir = pluginRoot.Parent;
		DirectoryInfo? projectDir = pluginsDir?.Parent;
		string? engineDir = AngelscriptFunctionBindingConfigurationResolver.ResolveEngineDirectory(factory);

		BindingSettings bindingSettings = ReadBindingSettings(factory, runtimeBuildCsPath);
		HashSet<string> configuredModules = bindingSettings.Settings.NativeBindingTableModules;

		string clangBindExe = Path.Combine(pluginRoot.FullName, "Tools", "ClangBindTool", "Win64", "AngelscriptClangBindTool.exe");
		string? excludeFile = Path.Combine(pluginRoot.FullName, "Config", "NativeBindingExcludes.txt");
		string? cacheRoot = projectDir != null
			? Path.Combine(projectDir.FullName, "Intermediate", "AngelscriptNativeBindingCache")
			: null;
		string tablesDir = !string.IsNullOrEmpty(cacheRoot)
			? Path.Combine(cacheRoot, "Tables")
			: Path.Combine(pluginRoot.FullName, "Generated", "NativeBindingTables");
		string fallbackTablesDir = Path.Combine(pluginRoot.FullName, "Generated", "NativeBindingTables");
		bool canAutoInvoke = File.Exists(clangBindExe)
			&& !string.IsNullOrEmpty(engineDir)
			&& !string.IsNullOrEmpty(cacheRoot);

		int injectedCount = 0;
		int autoRefreshedCount = 0;
		int cacheHitCount = 0;

		foreach (UhtModule module in factory.Session.Modules)
		{
			string modName = module.ShortName;
			string fileName = $"AS_NativeBinding_{modName}.gen.cpp";
			string sourcePath = Path.Combine(tablesDir, fileName);

			bool isConfigured = configuredModules.Contains(modName);
			if (isConfigured && canAutoInvoke)
			{
				Directory.CreateDirectory(tablesDir);
				TryAutoRefreshNativeBindingTable(
					module,
					clangBindExe,
					engineDir!,
					excludeFile,
					cacheRoot!,
					tablesDir,
					sourcePath,
					ref autoRefreshedCount,
					ref cacheHitCount);
			}

			if (!File.Exists(sourcePath))
			{
				string fallbackPath = Path.Combine(fallbackTablesDir, fileName);
				if (File.Exists(fallbackPath))
				{
					sourcePath = fallbackPath;
				}
				else
				{
					continue;
				}
			}
			factory.AddExternalDependency(sourcePath);
			string outPath = Path.Combine(module.Module.OutputDirectory, fileName);
			factory.CommitOutput(outPath, File.ReadAllText(sourcePath));
			generatedPaths.Add(outPath);
			injectedCount++;
		}

		if (injectedCount > 0)
		{
			Console.WriteLine($"AngelscriptUHTTool NativeBindingTables: injected={injectedCount}, autoRefreshed={autoRefreshedCount}, cacheHits={cacheHitCount}");
		}
		return injectedCount;
	}

	private static void TryAutoRefreshNativeBindingTable(
		UhtModule module,
		string clangBindExe,
		string engineDir,
		string? excludeFile,
		string cacheRoot,
		string tablesDir,
		string expectedOutFile,
		ref int autoRefreshedCount,
		ref int cacheHitCount)
	{
		string modName = module.ShortName;
		string? rspDir = ResolveModuleGcdRspDir(engineDir, modName, module.Module.BaseDirectory);
		if (rspDir == null)
		{
			return;
		}
		string rspPath = Path.Combine(rspDir, $"{modName}.Shared.rsp");
		string defsPath = Path.Combine(rspDir, "Definitions.h");
		if (!File.Exists(rspPath) || !File.Exists(defsPath))
		{
			return;
		}

		// Collect UHT-known UCLASS headers in Public/Classes for this module
		List<string> headerPaths = new();
		foreach (UhtHeaderFile hf in module.Headers)
		{
			string normalized = hf.FilePath.Replace('\\', '/');
			if (normalized.Contains("/Public/", StringComparison.OrdinalIgnoreCase)
				|| normalized.Contains("/Classes/", StringComparison.OrdinalIgnoreCase))
			{
				if (File.Exists(hf.FilePath))
				{
					headerPaths.Add(hf.FilePath);
				}
			}
		}
		if (headerPaths.Count == 0)
		{
			return;
		}
		headerPaths.Sort(StringComparer.OrdinalIgnoreCase);

		// Fast mtime stamp check (< 1 ms per module) before spawning ClangBindTool
		Directory.CreateDirectory(cacheRoot);
		string stampPath = Path.Combine(cacheRoot, $"{modName}.mtime.sha256");
		StringBuilder sb = new();
		sb.AppendLine(modName);
		long maxInputTicks = 0;
		if (!string.IsNullOrEmpty(excludeFile) && File.Exists(excludeFile))
		{
			long t = File.GetLastWriteTimeUtc(excludeFile).Ticks;
			if (t > maxInputTicks) maxInputTicks = t;
			sb.AppendLine($"EXCL:{t}");
		}
		foreach (string hp in headerPaths)
		{
			long t = File.GetLastWriteTimeUtc(hp).Ticks;
			if (t > maxInputTicks) maxInputTicks = t;
			sb.Append(hp).Append('|').Append(t).Append('\n');
		}
		string currentStamp = Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(sb.ToString())));
		if (File.Exists(expectedOutFile))
		{
			if (File.Exists(stampPath) && string.Equals(File.ReadAllText(stampPath).Trim(), currentStamp, StringComparison.Ordinal))
			{
				cacheHitCount++;
				return;
			}
			if (!File.Exists(stampPath) && File.GetLastWriteTimeUtc(expectedOutFile).Ticks >= maxInputTicks)
			{
				File.WriteAllText(stampPath, currentStamp);
				cacheHitCount++;
				return;
			}
		}

		// Mtime changed or output missing: invoke AngelscriptClangBindTool with Blake3 content cache
		string headerListPath = Path.Combine(cacheRoot, $"headers_{modName}.txt");
		string blake3CachePath = Path.Combine(cacheRoot, $"{modName}.blake3");
		File.WriteAllLines(headerListPath, headerPaths, new UTF8Encoding(false));

		string filterToken = module.Module.BaseDirectory.Replace('\\', '/').TrimEnd('/') + "/";
		int sourceIdx = filterToken.IndexOf("/Source/", StringComparison.OrdinalIgnoreCase);
		if (sourceIdx >= 0)
		{
			filterToken = filterToken[(sourceIdx + 1)..];
		}

		string engineSourceDir = Path.Combine(engineDir, "Source");
		List<string> args = new()
		{
			"--module", modName,
			"--target-mode", "InModuleTable",
			"--header-list", headerListPath,
			"--batch-size", "150",
			"--rsp", rspPath,
			"--definitions", defsPath,
			"--base-dir", engineSourceDir,
			"--filter-header", filterToken,
			"--uobject-methods-only",
			"--cache-file", blake3CachePath,
			"--out-shards", tablesDir,
		};
		if (!string.IsNullOrEmpty(excludeFile) && File.Exists(excludeFile))
		{
			args.Add("--exclude-file");
			args.Add(excludeFile);
		}

		ProcessStartInfo psi = new()
		{
			FileName = clangBindExe,
			UseShellExecute = false,
			RedirectStandardOutput = true,
			RedirectStandardError = true,
			CreateNoWindow = true,
		};
		string engineBinWin64 = Path.Combine(engineDir, "Binaries", "Win64");
		if (Directory.Exists(engineBinWin64))
		{
			string existingPath = Environment.GetEnvironmentVariable("PATH") ?? string.Empty;
			psi.Environment["PATH"] = string.IsNullOrEmpty(existingPath)
				? engineBinWin64
				: $"{engineBinWin64};{existingPath}";
		}
		foreach (string a in args)
		{
			psi.ArgumentList.Add(a);
		}
		using Process? proc = Process.Start(psi);
		if (proc == null)
		{
			return;
		}
		Task<string> stderrTask = Task.Run(() => proc.StandardError.ReadToEnd());
		proc.StandardOutput.ReadToEnd();
		stderrTask.GetAwaiter().GetResult();
		proc.WaitForExit();
		if (proc.ExitCode == 0 && File.Exists(expectedOutFile))
		{
			File.WriteAllText(stampPath, currentStamp);
			autoRefreshedCount++;
		}
	}

	private static string? ResolveModuleGcdRspDir(string engineDir, string modName, string moduleBaseDir)
	{
		string engineCandidate = Path.Combine(engineDir, "Intermediate", "Build", "Win64", "x64", "UnrealEditorGCD", "Development", modName);
		if (Directory.Exists(engineCandidate))
		{
			return engineCandidate;
		}
		// Check plugin intermediate dir (e.g. Engine/Plugins/FX/Niagara/Intermediate/...)
		DirectoryInfo? dir = new(moduleBaseDir);
		while (dir != null)
		{
			if (string.Equals(dir.Name, "Source", StringComparison.OrdinalIgnoreCase) && dir.Parent != null)
			{
				string pluginCandidate = Path.Combine(dir.Parent.FullName, "Intermediate", "Build", "Win64", "x64", "UnrealEditorGCD", "Development", modName);
				if (Directory.Exists(pluginCandidate))
				{
					return pluginCandidate;
				}
				break;
			}
			dir = dir.Parent;
		}
		return null;
	}

	private static string LoadLayoutVersion(IUhtExportFactory factory)
	{
		string runtimeBuildCsPath = AngelscriptFunctionBindingConfigurationResolver.ResolveRuntimeBuildCsPath(factory);
		DirectoryInfo? sourceDirectory = Directory.GetParent(Path.GetDirectoryName(runtimeBuildCsPath)!);
		IEnumerable<string> candidates = sourceDirectory == null
			? Array.Empty<string>()
			: new[] { Path.Combine(sourceDirectory.FullName, "AngelscriptUHTTool", LayoutVersionFileName) };
		foreach (string candidate in candidates)
		{
			if (File.Exists(candidate))
			{
				factory.AddExternalDependency(candidate);
				string token = File.ReadAllLines(candidate).FirstOrDefault(static line => line.Trim().Length > 0 && !line.TrimStart().StartsWith('#'))?.Trim() ?? string.Empty;
				if (!Regex.IsMatch(token, "^0x[0-9A-Fa-f]{8}$"))
				{
					throw new InvalidDataException($"Invalid native module function binding layout version token '{token}' in {candidate}.");
				}
				return token;
			}
		}
		throw new FileNotFoundException($"Unable to locate {LayoutVersionFileName} for native module function binding generation.");
	}

	private static bool ShouldGenerate(UhtClass classObj, UhtFunction function)
	{
		return classObj.HeaderFile != null && AngelscriptFunctionBindingPolicy.IsEligible(classObj, function, IsSupportedHeader(classObj.HeaderFile.FilePath));
	}

	private static bool IsSupportedHeader(string headerPath)
	{
		string normalizedPath = headerPath.Replace('\\', '/');
		return !normalizedPath.Contains("/Private/", StringComparison.OrdinalIgnoreCase) && !normalizedPath.EndsWith("/Components/InstancedSkinnedMeshComponent.h", StringComparison.OrdinalIgnoreCase);
	}

	private static string? ResolveEditorOnlyGuard(UhtFunction function)
	{
		if (!function.FunctionFlags.HasAnyFlags(EFunctionFlags.EditorOnly))
		{
			return null;
		}
		bool withEditor = function.DefineScope.ToString().Split(',', StringSplitOptions.TrimEntries).Contains("Editor", StringComparer.Ordinal);
		bool withEditorOnlyData = (function.DefineScope & UhtDefineScope.EditorOnlyData) != 0;
		return withEditorOnlyData && !withEditor ? "WITH_EDITORONLY_DATA" : "WITH_EDITOR";
	}

	private static bool TryCollectReferencedIncludes(IUhtExportFactory factory, AngelscriptFunctionSignature signature, UhtFunction function, SortedSet<string> includes, out string? failureReason)
	{
		if (function.ReturnProperty is UhtProperty returnProperty && !TryAddReferencedInclude(factory, returnProperty, includes, out failureReason))
		{
			return false;
		}
		if (!TryAddStructIncludeByTypeName(factory, signature.ReturnType, includes, out failureReason))
		{
			return false;
		}
		int parameterIndex = 0;
		foreach (UhtType parameterType in function.ParameterProperties.Span)
		{
			if (parameterType is UhtProperty property && !TryAddReferencedInclude(factory, property, includes, out failureReason))
			{
				return false;
			}
			if (parameterIndex < signature.ParameterTypes.Count && !TryAddStructIncludeByTypeName(factory, signature.ParameterTypes[parameterIndex], includes, out failureReason))
			{
				return false;
			}
			parameterIndex++;
		}
		failureReason = null;
		return true;
	}

	private static bool TryAddReferencedInclude(IUhtExportFactory factory, UhtProperty property, SortedSet<string> includes, out string? failureReason)
	{
		if (property is not UhtStructProperty structProperty || structProperty.ScriptStruct.IsCoreType)
		{
			failureReason = null;
			return true;
		}
		string path = structProperty.ScriptStruct.HeaderFile.FilePath;
		if (string.IsNullOrEmpty(path) || !IsSupportedHeader(path))
		{
			failureReason = "native-module-function-binding-struct-header-unavailable";
			return false;
		}
		factory.AddExternalDependency(path);
		includes.Add(factory.GetModuleShortestIncludePath(structProperty.ScriptStruct.HeaderFile.Module, path).Replace('\\', '/'));
		failureReason = null;
		return true;
	}

	private static bool TryAddStructIncludeByTypeName(IUhtExportFactory factory, string typeName, SortedSet<string> includes, out string? failureReason)
	{
		string structName = ExtractStructTypeName(typeName);
		if (structName.Length == 0 || factory.Session.FindType(null, UhtFindOptions.SourceName | UhtFindOptions.ScriptStruct, structName) is not UhtScriptStruct scriptStruct || scriptStruct.IsCoreType)
		{
			failureReason = null;
			return true;
		}
		string path = scriptStruct.HeaderFile.FilePath;
		if (string.IsNullOrEmpty(path) || !IsSupportedHeader(path))
		{
			failureReason = "native-module-function-binding-struct-header-unavailable";
			return false;
		}
		factory.AddExternalDependency(path);
		includes.Add(factory.GetModuleShortestIncludePath(scriptStruct.HeaderFile.Module, path).Replace('\\', '/'));
		failureReason = null;
		return true;
	}

	private static string ExtractStructTypeName(string typeName)
	{
		string normalized = typeName.Replace("const ", string.Empty, StringComparison.Ordinal).Replace("&", string.Empty, StringComparison.Ordinal).Replace("*", string.Empty, StringComparison.Ordinal).Trim();
		if (normalized.StartsWith("struct ", StringComparison.Ordinal)) normalized = normalized["struct ".Length..].Trim();
		if (normalized.Contains('<', StringComparison.Ordinal)) return string.Empty;
		if (normalized.StartsWith("::", StringComparison.Ordinal)) normalized = normalized[2..];
		int scopeIndex = normalized.LastIndexOf("::", StringComparison.Ordinal);
		if (scopeIndex >= 0) normalized = normalized[(scopeIndex + 2)..];
		return normalized.StartsWith("F", StringComparison.Ordinal) ? normalized : string.Empty;
	}
}
