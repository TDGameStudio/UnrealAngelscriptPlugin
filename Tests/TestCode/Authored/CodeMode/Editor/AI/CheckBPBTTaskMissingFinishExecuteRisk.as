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
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray RiskyTasks;
int32 ScannedBTTaskBlueprints = 0;
int32 MissingFinishExecuteCount = 0;
int32 MissingFinishAbortCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("Blueprint"))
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
	bool bImplementsExecute = BlueprintAudit::HasEventNode(BP, FName("ReceiveExecute")) || BlueprintAudit::HasEventNode(BP, FName("ReceiveExecuteAI"));
	bool bCallsFinishExecute = BlueprintAudit::HasFunctionCallNode(BP, FName("FinishExecute"));
	bool bImplementsAbort = BlueprintAudit::HasEventNode(BP, FName("ReceiveAbort")) || BlueprintAudit::HasEventNode(BP, FName("ReceiveAbortAI"));
	bool bCallsFinishAbort = BlueprintAudit::HasFunctionCallNode(BP, FName("FinishAbort"));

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
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} Blueprint BTTasks at risk of hanging AI execution ({} missing FinishExecute, {} missing FinishAbort).", RiskyTasks.Num(), MissingFinishExecuteCount, MissingFinishAbortCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Blueprint BTTask assets properly invoke FinishExecute and FinishAbort.", ScannedBTTaskBlueprints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
