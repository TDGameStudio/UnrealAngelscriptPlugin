/**
 * @version v1
 * @summary Verifies that data-only Blueprints contain no executable graph nodes and compile cleanly with zero warnings or errors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * verify-data-only-blueprints-compile-clean
 */
/**
 * @begin verify-data-only-blueprints-compile-clean
 * @summary Identifies data-only Blueprints via BlueprintAudit::GetAllNodes, compiles them, and reports any unexpected compiler issues.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray BrokenDataOnlyBlueprints;
int32 DataOnlyCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	TArray<FBlueprintGraphNodeInfo> Nodes;
	BlueprintAudit::GetAllNodes(BP, Nodes);
	if (Nodes.Num() > 0)
	{
		continue;
	}

	DataOnlyCount += 1;
	FBlueprintCompileReport CompileReport = BlueprintAudit::CompileWithReport(BP);
	if (CompileReport.ErrorCount > 0 || CompileReport.WarningCount > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("blueprintPath", Asset.PackageName.ToString());
		Entry.SetStringField("status", FString::Format("{}", CompileReport.Status));
		Entry.SetNumberField("errorCount", CompileReport.ErrorCount);
		Entry.SetNumberField("warningCount", CompileReport.WarningCount);
		BrokenDataOnlyBlueprints.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("dataOnlyBlueprintCount", DataOnlyCount);
Report.SetNumberField("uncleanDataOnlyCount", BrokenDataOnlyBlueprints.Num());
Report.SetArrayField("uncleanDataOnlyBlueprints", BrokenDataOnlyBlueprints);

if (BrokenDataOnlyBlueprints.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} data-only Blueprints with compile errors or warnings out of {}.", BrokenDataOnlyBlueprints.Num(), DataOnlyCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} data-only Blueprints compiled cleanly with zero warnings or errors.", DataOnlyCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
