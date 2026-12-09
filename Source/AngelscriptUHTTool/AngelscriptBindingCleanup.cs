using System;
using System.Collections.Generic;
using System.IO;
using EpicGames.UHT.Types;
using EpicGames.UHT.Utils;

namespace AngelscriptUHTTool;

internal static class AngelscriptBindingCleanup
{
	private static readonly string[] StalePatterns =
	[
		"AS_Binding_*.gen.cpp",
		"AS_NativeBinding_*.gen.cpp",
		"AS_FunctionBinding_*.gen.cpp",
		"AS_FunctionBinding_*.cpp",
		"AS_FunctionTable_*.gen.cpp",
	];

	internal static int DeleteStaleOutputs(IUhtExportFactory factory, HashSet<string> activeGeneratedPaths)
	{
		int deletedCount = 0;
		HashSet<string> visitedDirs = new(StringComparer.OrdinalIgnoreCase);

		foreach (UhtModule module in factory.Session.Modules)
		{
			string outputDir = module.Module.OutputDirectory;
			if (string.IsNullOrEmpty(outputDir) || !Directory.Exists(outputDir) || !visitedDirs.Add(outputDir))
			{
				continue;
			}

			foreach (string pattern in StalePatterns)
			{
				foreach (string candidate in Directory.GetFiles(outputDir, pattern, SearchOption.TopDirectoryOnly))
				{
					string normalized = Path.GetFullPath(candidate);
					if (activeGeneratedPaths.Contains(normalized))
					{
						continue;
					}

					try
					{
						File.Delete(normalized);
						deletedCount++;
					}
					catch (IOException)
					{
					}
					catch (UnauthorizedAccessException)
					{
					}
				}
			}
		}

		return deletedCount;
	}
}
