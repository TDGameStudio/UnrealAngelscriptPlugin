/**
 * @version v1
 * @summary Runs a cancellable FScopedSlowTask sweep across /Game/ assets with progress dialog updates and clean partial-result reporting on user cancel.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * run-cancellable-slow-task-asset-sweep
 */
/**
 * @begin run-cancellable-slow-task-asset-sweep
 * @summary Sweeps /Game/ assets inside an FScopedSlowTask dialog, polls ShouldCancel every step, and emits accurate partial or complete totals.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

int32 TotalAssets = Assets.Num();
int32 Processed = 0;
int32 RedirectorCount = 0;
bool bWasCancelled = false;

FScopedSlowTask SlowTask(float32(FMath::Max(1, TotalAssets)), "Auditing /Game/ asset inventory...");
SlowTask.MakeDialog(true);

for (int32 Index = 0; Index < TotalAssets; ++Index)
{
	if (SlowTask.ShouldCancel())
	{
		bWasCancelled = true;
		UE_LOGFMT(LogAngelscript, Warning, "Asset sweep cancelled by user at item {}/{}.", Processed, TotalAssets);
		break;
	}

	FAssetData Entry = Assets[Index];
	SlowTask.EnterProgressFrame(1.0f, FString::Format("Inspecting {} ({}/{})", Entry.AssetName, Index + 1, TotalAssets));

	if (Entry.IsRedirector())
	{
		RedirectorCount += 1;
	}
	Processed += 1;
}

FJsonObject Report;
Report.SetNumberField("totalDiscovered", TotalAssets);
Report.SetNumberField("processedCount", Processed);
Report.SetNumberField("redirectorCount", RedirectorCount);
Report.SetBoolField("cancelled", bWasCancelled);
Report.SetNumberField("completionPercent", TotalAssets > 0 ? (float32(Processed) * 100.0f) / float32(TotalAssets) : 100.0f);

UE_LOGFMT(LogAngelscript, Log, "SlowTask sweep processed {}/{} assets (redirectors={}, cancelled={}).", Processed, TotalAssets, RedirectorCount, bWasCancelled);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
