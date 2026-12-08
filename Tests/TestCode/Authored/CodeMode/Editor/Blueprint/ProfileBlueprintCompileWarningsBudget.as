/**
 * @version v1
 * @summary Enforces a Blueprint compiler warning budget across UI and Character folders using BlueprintAudit::CompileWithReport.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * profile-blueprint-compile-warnings-budget
 */
/**
 * @begin profile-blueprint-compile-warnings-budget
 * @summary Compiles Blueprints in /Game/UI and /Game/Characters and flags assets whose warning count exceeds the allowed budget.
 * @topic CodeMode
 */
const int32 MaxWarningsPerBlueprint = 2;

TArray<FName> TargetFolders;
TargetFolders.Add(FName("/Game/UI"));
TargetFolders.Add(FName("/Game/Characters"));

FJsonArray OverBudgetBlueprints;
int32 TotalChecked = 0;
int32 TotalWarnings = 0;

for (int32 FIdx = 0; FIdx < TargetFolders.Num(); ++FIdx)
{
	TArray<FAssetData> Assets;
	IAssetRegistry::GetAssetsByPath(TargetFolders[FIdx], Assets, true);

	for (int32 Index = 0; Index < Assets.Num(); ++Index)
	{
		FAssetData Asset = Assets[Index];
		if (Asset.AssetClassPath.AssetName != FName("Blueprint") && Asset.AssetClassPath.AssetName != FName("WidgetBlueprint"))
		{
			continue;
		}

		UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
		if (BP == nullptr)
		{
			continue;
		}

		TotalChecked += 1;
		FBlueprintCompileReport CompileReport = BlueprintAudit::CompileWithReport(BP);
		TotalWarnings += CompileReport.WarningCount;

		if (CompileReport.WarningCount > MaxWarningsPerBlueprint)
		{
			FJsonObject Entry;
			Entry.SetStringField("blueprintPath", Asset.PackageName.ToString());
			Entry.SetStringField("folder", TargetFolders[FIdx].ToString());
			Entry.SetNumberField("warningCount", CompileReport.WarningCount);
			Entry.SetNumberField("errorCount", CompileReport.ErrorCount);
			OverBudgetBlueprints.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("maxWarningsPerBlueprint", MaxWarningsPerBlueprint);
Report.SetNumberField("totalBlueprintsChecked", TotalChecked);
Report.SetNumberField("totalWarningsObserved", TotalWarnings);
Report.SetNumberField("overBudgetCount", OverBudgetBlueprints.Num());
Report.SetArrayField("overBudgetBlueprints", OverBudgetBlueprints);

if (OverBudgetBlueprints.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "{} Blueprints exceeded the warning budget of {} (total warnings: {}).", OverBudgetBlueprints.Num(), MaxWarningsPerBlueprint, TotalWarnings);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UI and Character Blueprints are within the warning budget ({} total warnings).", TotalChecked, TotalWarnings);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
