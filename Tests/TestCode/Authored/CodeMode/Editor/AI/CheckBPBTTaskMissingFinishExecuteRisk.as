/**
 * @version v1
 * @summary Audits Blueprint subclasses of UBTTask_BlueprintBase to detect execution graphs that override ReceiveExecuteAI without calling FinishExecute.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BPGraph
 *
 * check-bpbt-task-missing-finish-execute-risk
 */
/**
 * @begin check-bpbt-task-missing-finish-execute-risk
 * @summary Inspects UEdGraph nodes on every Blueprint inheriting from UBTTask_BlueprintBase to flag tasks with ReceiveExecute/ReceiveExecuteAI events that lack FinishExecute or FinishAbort calls.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game", Assets, true);

FJsonArray RiskyTasks;
int32 ScannedBTTaskBlueprints = 0;
int32 MissingFinishExecuteCount = 0;
int32 MissingFinishAbortCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != n"Blueprint")
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Assets[Index].GetAsset());
	if (BP == nullptr || BP.ParentClass == nullptr)
	{
		continue;
	}

	if (!BP.ParentClass.IsChildOf(UBTTask_BlueprintBase::StaticClass()))
	{
		continue;
	}

	ScannedBTTaskBlueprints += 1;
	bool bImplementsExecute = BlueprintAudit::HasEventNode(BP, n"ReceiveExecute") || BlueprintAudit::HasEventNode(BP, n"ReceiveExecuteAI");
	bool bCallsFinishExecute = BlueprintAudit::HasFunctionCallNode(BP, n"FinishExecute");
	bool bImplementsAbort = BlueprintAudit::HasEventNode(BP, n"ReceiveAbort") || BlueprintAudit::HasEventNode(BP, n"ReceiveAbortAI");
	bool bCallsFinishAbort = BlueprintAudit::HasFunctionCallNode(BP, n"FinishAbort");

	bool bExecuteRisk = bImplementsExecute && !bCallsFinishExecute;
	bool bAbortRisk = bImplementsAbort && !bCallsFinishAbort;

	if (bExecuteRisk || bAbortRisk)
	{
		if (bExecuteRisk)
		{
			MissingFinishExecuteCount += 1;
		}
		if (bAbortRisk)
		{
			MissingFinishAbortCount += 1;
		}

		FJsonObject Entry;
		Entry.SetStringField("blueprintPath", BP.GetPathName());
		Entry.SetBoolField("implementsExecute", bImplementsExecute);
		Entry.SetBoolField("callsFinishExecute", bCallsFinishExecute);
		Entry.SetBoolField("implementsAbort", bImplementsAbort);
		Entry.SetBoolField("callsFinishAbort", bCallsFinishAbort);
		RiskyTasks.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBTTaskBlueprints", ScannedBTTaskBlueprints);
Report.SetNumberField("missingFinishExecuteCount", MissingFinishExecuteCount);
Report.SetNumberField("missingFinishAbortCount", MissingFinishAbortCount);
Report.SetArrayField("riskyTasks", RiskyTasks);

if (RiskyTasks.Num() > 0)
{
	Warning(f"Flagged {RiskyTasks.Num()} Blueprint BTTasks at risk of hanging AI execution ({MissingFinishExecuteCount} missing FinishExecute, {MissingFinishAbortCount} missing FinishAbort).");
}
else
{
	Log(f"All {ScannedBTTaskBlueprints} Blueprint BTTask assets properly invoke FinishExecute and FinishAbort.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
