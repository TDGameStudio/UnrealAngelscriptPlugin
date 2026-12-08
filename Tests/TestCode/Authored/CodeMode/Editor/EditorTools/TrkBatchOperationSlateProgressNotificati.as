/**
 * @version v1
 * @summary Tracks a multi-step asset validation sweep using a persistent FSlateNotificationManager progress notification item.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * track-batch-operation-with-slate-progress-notification
 */
/**
 * @begin track-batch-operation-with-slate-progress-notification
 * @summary Creates a pending Slate notification handle, updates progress text across AssetRegistry batches, and finalizes its completion state.
 * @topic CodeMode
 */
TArray<FAssetData> ProjectAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), ProjectAssets, true);

int32 SampleLimit = ProjectAssets.Num() < 200 ? ProjectAssets.Num() : 200;
int32 NotificationHandle = EditorNotifications::BeginProgressNotification("CodeMode: Auditing /Game asset metadata...");

int32 MissingClassCount = 0;
int32 StepInterval = 50;

for (int32 Idx = 0; Idx < SampleLimit; ++Idx)
{
	FAssetData Asset = ProjectAssets[Idx];
	if (Asset.AssetClassPath.AssetName == NAME_None)
	{
		MissingClassCount += 1;
	}

	if (Idx > 0 && (Idx % StepInterval) == 0)
	{
		EditorNotifications::UpdateProgressNotification(NotificationHandle, FString::Format("CodeMode: Audited {}/{} assets...", Idx, SampleLimit));
	}
}

bool bClean = MissingClassCount == 0;
FString FinalText = FString::Format("CodeMode Audit Complete: {} assets checked, {} invalid class paths.", SampleLimit, MissingClassCount);
EditorNotifications::CompleteProgressNotification(
	NotificationHandle,
	FinalText,
	bClean ? ENotificationCompletionState::Success : ENotificationCompletionState::Fail
);

FJsonObject Report;
Report.SetNumberField("notificationHandle", NotificationHandle);
Report.SetNumberField("auditedAssetCount", SampleLimit);
Report.SetNumberField("missingClassCount", MissingClassCount);
Report.SetBoolField("clean", bClean);

UE_LOGFMT(LogAngelscript, Log, "{}", FinalText);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
