using System;
using EpicGames.UHT.Tables;
using EpicGames.UHT.Utils;

namespace AngelscriptUHTTool;

[UnrealHeaderTool]
internal static class AngelscriptBindingExporter
{
	[UhtExporter(
		Name = "AngelscriptBindings",
		Description = "Exports Angelscript in-module C++ binding tables",
		Options = UhtExporterOptions.Default,
		CppFilters = ["AS_Binding_*.gen.cpp", "AS_NativeBinding_*.gen.cpp", "AS_FunctionBinding_*.gen.cpp", "AS_FunctionBinding_*.cpp"],
		ModuleName = "AngelscriptRuntime")]
	private static void Export(IUhtExportFactory factory)
	{
		int generatedFileCount = AngelscriptBindingGenerator.Generate(factory);
		Console.WriteLine("AngelscriptUHTTool binding exporter wrote {0} generated files.", generatedFileCount);
	}
}
