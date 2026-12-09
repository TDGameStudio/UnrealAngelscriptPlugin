using System;
using System.Collections.Generic;
using System.IO;
using System.Text.Json;
using EpicGames.UHT.Types;
using EpicGames.UHT.Utils;

namespace AngelscriptUHTTool;

internal sealed record AngelscriptModuleGenerationStat(
	string ModuleName,
	string Status,
	string Policy,
	string TargetScope,
	string? Detail);

internal static class AngelscriptBindingDiagnostics
{
	private static readonly JsonSerializerOptions JsonOptions = new()
	{
		WriteIndented = true,
	};

	internal static void WriteStatistics(
		IUhtExportFactory factory,
		UhtModule runtimeModule,
		AngelscriptBindingMode bindingMode,
		List<AngelscriptModuleGenerationStat> moduleStats,
		int deletedStaleCount)
	{
		int generatedCount = moduleStats.FindAll(m => m.Status == "refreshed" || m.Status == "cache-hit" || m.Status == "prebuilt-fallback").Count;
		var payload = new
		{
			bindingMode = bindingMode.ToString(),
			configuredModuleCount = moduleStats.Count,
			generatedModuleCount = generatedCount,
			deletedStaleFileCount = deletedStaleCount,
			modules = moduleStats,
		};

		string statsPath = Path.Combine(runtimeModule.Module.OutputDirectory, "AS_BindingStatistics.json");
		string json = JsonSerializer.Serialize(payload, JsonOptions);
		factory.CommitOutput(statsPath, json);
	}
}
