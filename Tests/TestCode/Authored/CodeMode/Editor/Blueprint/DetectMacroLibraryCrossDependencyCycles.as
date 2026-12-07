/**
 * @version v1
 * @summary Detects deep macro nesting and circular cross-references across Blueprint Macro Libraries.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * detect-macro-library-cross-dependency-cycles
 */
/**
 * @begin detect-macro-library-cross-dependency-cycles
 * @summary Inspects UK2Node_MacroInstance graphs in Blueprint Macro Libraries to flag deep nesting chains and mutual library cycles.
 * @topic CodeMode
 */
TArray<FAssetData> MacroLibraryAssets;
IAssetRegistry::GetAssetsByPath(n"/Game", MacroLibraryAssets, true);

const int32 MaxMacroNestingDepth = 4;
FJsonArray DeepNestingFindings;
FJsonArray LibraryCycles;
int32 AuditedLibraries = 0;

for (int32 Index = 0; Index < MacroLibraryAssets.Num(); ++Index)
{
	FAssetData Asset = MacroLibraryAssets[Index];
	if (Asset.AssetClassPath.AssetName != n"BlueprintMacroLibrary")
	{
		continue;
	}

	AuditedLibraries += 1;
	FString PackagePath = f"{Asset.PackageName}";
	TArray<FBlueprintMacroAuditInfo> Macros = BlueprintAudit::AnalyzeMacroLibrary(PackagePath);

	for (int32 MacroIdx = 0; MacroIdx < Macros.Num(); ++MacroIdx)
	{
		FBlueprintMacroAuditInfo Macro = Macros[MacroIdx];
		if (Macro.MaxNestingDepth > MaxMacroNestingDepth)
		{
			FJsonObject NestEntry;
			NestEntry.SetStringField("libraryPackage", PackagePath);
			NestEntry.SetStringField("macroName", Macro.MacroName);
			NestEntry.SetNumberField("nestingDepth", Macro.MaxNestingDepth);
			NestEntry.SetNumberField("expandedNodeEstimate", Macro.ExpandedNodeCount);
			DeepNestingFindings.AddObject(NestEntry);
		}

		if (Macro.bHasCrossLibraryCycle)
		{
			FJsonObject CycleEntry;
			CycleEntry.SetStringField("libraryPackage", PackagePath);
			CycleEntry.SetStringField("macroName", Macro.MacroName);
			CycleEntry.SetStringField("cyclePath", Macro.CycleDescription);
			LibraryCycles.AddObject(CycleEntry);
			Warning(f"Circular macro library dependency in {PackagePath}::{Macro.MacroName}: {Macro.CycleDescription}");
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMacroLibraries", AuditedLibraries);
Report.SetNumberField("deepNestingCount", DeepNestingFindings.Num());
Report.SetNumberField("cycleCount", LibraryCycles.Num());
Report.SetArrayField("deepNesting", DeepNestingFindings);
Report.SetArrayField("cycles", LibraryCycles);

Log(f"Audited {AuditedLibraries} Macro Libraries: {DeepNestingFindings.Num()} deep nesting warnings and {LibraryCycles.Num()} circular dependencies.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
