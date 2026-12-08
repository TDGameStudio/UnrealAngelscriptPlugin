/**
 * @version v1
 * @summary Compiles Blueprints under /Game/Blueprints and reports compile errors, warnings, and failing K2Nodes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-blueprint-compile-errors-and-warnings
 */
/**
 * @begin check-blueprint-compile-errors-and-warnings
 * @summary Compiles Blueprints under /Game/Blueprints via BlueprintAudit::CompileWithReport and summarizes error and warning counts.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Blueprints"), BlueprintAssets, true);

FJsonArray FailingBlueprints;
int32 ScannedCount = 0;
int32 ErrorBlueprintCount = 0;
int32 WarningBlueprintCount = 0;
int32 TotalErrors = 0;
int32 TotalWarnings = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	ScannedCount += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	FBlueprintCompileAuditReport CompileReport = BlueprintAudit::CompileWithReport(PackagePath);

	if (CompileReport.ErrorCount == 0 && CompileReport.WarningCount == 0)
	{
		continue;
	}

	if (CompileReport.ErrorCount > 0)
	{
		ErrorBlueprintCount += 1;
		TotalErrors += CompileReport.ErrorCount;
	}
	if (CompileReport.WarningCount > 0)
	{
		WarningBlueprintCount += 1;
		TotalWarnings += CompileReport.WarningCount;
	}

	FJsonObject Entry;
	Entry.SetStringField("package", PackagePath);
	Entry.SetStringField("status", CompileReport.StatusName);
	Entry.SetNumberField("errorCount", CompileReport.ErrorCount);
	Entry.SetNumberField("warningCount", CompileReport.WarningCount);

	FJsonArray Messages;
	for (int32 MsgIdx = 0; MsgIdx < CompileReport.Messages.Num(); ++MsgIdx)
	{
		Messages.AddString(CompileReport.Messages[MsgIdx]);
	}
	Entry.SetArrayField("messages", Messages);
	FailingBlueprints.AddObject(Entry);
	UE_LOGFMT(LogAngelscript, Warning, "Blueprint compile issue in {}: {} errors, {} warnings.", PackagePath, CompileReport.ErrorCount, CompileReport.WarningCount);
}

FJsonObject Report;
Report.SetNumberField("scannedBlueprints", ScannedCount);
Report.SetNumberField("blueprintsWithErrors", ErrorBlueprintCount);
Report.SetNumberField("blueprintsWithWarnings", WarningBlueprintCount);
Report.SetNumberField("totalErrors", TotalErrors);
Report.SetNumberField("totalWarnings", TotalWarnings);
Report.SetArrayField("failingBlueprints", FailingBlueprints);

UE_LOGFMT(LogAngelscript, Log, "Compiled {} Blueprints: {} with errors ({}), {} with warnings ({}).", ScannedCount, ErrorBlueprintCount, TotalErrors, WarningBlueprintCount, TotalWarnings);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
