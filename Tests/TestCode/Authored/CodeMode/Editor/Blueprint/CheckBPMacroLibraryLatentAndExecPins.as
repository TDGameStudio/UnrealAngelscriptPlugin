/**
 * @version v1
 * @summary Audits UBlueprintMacroLibrary graphs for unlinked output exec pins, latent node misuse, and oversized macro complexity.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BPGraph
 *
 * check-bp-macro-library-latent-and-exec-pins
 */
/**
 * @begin check-bp-macro-library-latent-and-exec-pins
 * @summary Walks MacroGraphs in BPTYPE_MacroLibrary assets to flag dead output exec tunnels and overly dense macro subgraphs.
 * @topic CodeMode
 */
const int32 MaxMacroNodeCount = 60;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game", Assets, true);

FJsonArray MacroIssues;
int32 ScannedMacroLibraries = 0;
int32 ScannedMacros = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != n"Blueprint")
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || BP.BlueprintType != EBlueprintType::BPTYPE_MacroLibrary)
	{
		continue;
	}

	ScannedMacroLibraries += 1;
	TArray<FMacroGraphAuditInfo> Macros;
	BlueprintAudit::GetMacroGraphs(BP, Macros);

	for (int32 MIdx = 0; MIdx < Macros.Num(); ++MIdx)
	{
		ScannedMacros += 1;
		FMacroGraphAuditInfo Macro = Macros[MIdx];

		bool bTooComplex = Macro.NodeCount > MaxMacroNodeCount;
		bool bUnlinkedOutputExec = Macro.UnlinkedOutputExecPinCount > 0;
		bool bUsesLatentInFunctionSafeMacro = Macro.bContainsLatentNode && !Macro.bMarkedLatentAllowed;

		if (bTooComplex || bUnlinkedOutputExec || bUsesLatentInFunctionSafeMacro)
		{
			FJsonObject Entry;
			Entry.SetStringField("macroLibraryPath", BP.GetPathName());
			Entry.SetStringField("macroName", Macro.MacroName.ToString());
			Entry.SetNumberField("nodeCount", Macro.NodeCount);
			Entry.SetNumberField("unlinkedOutputExecPins", Macro.UnlinkedOutputExecPinCount);
			Entry.SetBoolField("containsLatentNode", Macro.bContainsLatentNode);
			Entry.SetBoolField("exceedsNodeBudget", bTooComplex);
			MacroIssues.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMacroLibraries", ScannedMacroLibraries);
Report.SetNumberField("scannedMacros", ScannedMacros);
Report.SetNumberField("issueCount", MacroIssues.Num());
Report.SetArrayField("macroIssues", MacroIssues);

if (MacroIssues.Num() > 0)
{
	Warning(f"Found {MacroIssues.Num()} macro graph issues across {ScannedMacros} macros in {ScannedMacroLibraries} libraries.");
}
else
{
	Log(f"All {ScannedMacros} macros across {ScannedMacroLibraries} BlueprintMacroLibraries passed pin and complexity checks.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
