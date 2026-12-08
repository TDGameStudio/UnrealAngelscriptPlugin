/**
 * @version v1
 * @summary Batch compiles Gameplay Blueprints with BlueprintAudit::CompileWithReport and exports structured error and warning diagnostics.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * batch-compile-blueprints-with-error-report
 */
/**
 * @begin batch-compile-blueprints-with-error-report
 * @summary Compiles all Blueprints under /Game/Gameplay and aggregates EBlueprintStatus, error counts, warning counts, and failing messages.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), Assets, true);

FJsonArray CompileResults;
int32 TotalCompiled = 0;
int32 ErrorBlueprints = 0;
int32 WarningBlueprints = 0;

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

	TotalCompiled += 1;
	FBlueprintCompileReport CompileReport = BlueprintAudit::CompileWithReport(BP);

	if (CompileReport.ErrorCount > 0 || CompileReport.Status == EBlueprintStatus::BS_Error)
	{
		ErrorBlueprints += 1;
	}
	else if (CompileReport.WarningCount > 0 || CompileReport.Status == EBlueprintStatus::BS_UpToDateWithWarnings)
	{
		WarningBlueprints += 1;
	}

	if (CompileReport.ErrorCount > 0 || CompileReport.WarningCount > 0)
	{
		FJsonArray Messages;
		for (int32 MIdx = 0; MIdx < CompileReport.Messages.Num(); ++MIdx)
		{
			Messages.AddString(CompileReport.Messages[MIdx]);
		}

		FJsonObject Row;
		Row.SetStringField("blueprintPath", Asset.PackageName.ToString());
		Row.SetStringField("status", FString::Format("{}", CompileReport.Status));
		Row.SetNumberField("errorCount", CompileReport.ErrorCount);
		Row.SetNumberField("warningCount", CompileReport.WarningCount);
		Row.SetArrayField("messages", Messages);
		CompileResults.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetNumberField("totalCompiled", TotalCompiled);
Report.SetNumberField("errorBlueprintCount", ErrorBlueprints);
Report.SetNumberField("warningBlueprintCount", WarningBlueprints);
Report.SetArrayField("diagnostics", CompileResults);

if (ErrorBlueprints > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Batch compile finished: {} errors, {} warnings out of {} Gameplay Blueprints.", ErrorBlueprints, WarningBlueprints, TotalCompiled);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Batch compile succeeded cleanly across {} Gameplay Blueprints ({} with warnings).", TotalCompiled, WarningBlueprints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
