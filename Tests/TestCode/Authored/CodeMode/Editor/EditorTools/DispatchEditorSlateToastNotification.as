/**
 * @version v1
 * @summary Dispatches a structured Slate toast notification via FSlateNotificationManager with explicit severity, fade duration, and completion state.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * dispatch-editor-slate-toast-notification
 */
/**
 * @begin dispatch-editor-slate-toast-notification
 * @summary Audits current level actor count and posts a non-blocking editor toast notification through FSlateNotificationManager.
 * @topic CodeMode
 */
TArray<AActor> LevelActors;
GetAllActorsOfClass(LevelActors);

bool bOverBudget = LevelActors.Num() > 5000;
FString ToastTitle = bOverBudget
	? FString::Format("Level Actor Budget Warning: {} actors in current world.", LevelActors.Num())
	: FString::Format("Level Actor Check Passed: {} actors in current world.", LevelActors.Num());

FEditorNotificationRequest ToastReq;
ToastReq.Message = ToastTitle;
ToastReq.ExpireDurationSeconds = 5.0f;
ToastReq.FadeOutDurationSeconds = 0.5f;
ToastReq.bUseLargeFont = false;
ToastReq.CompletionState = bOverBudget ? ENotificationCompletionState::Fail : ENotificationCompletionState::Success;

bool bDispatched = EditorNotifications::ShowToast(ToastReq);

FJsonObject Report;
Report.SetBoolField("dispatched", bDispatched);
Report.SetNumberField("actorCount", LevelActors.Num());
Report.SetBoolField("overBudget", bOverBudget);
Report.SetStringField("toastMessage", ToastTitle);

UE_LOGFMT(LogAngelscript, Log, "Dispatched Slate toast notification (ok={}): {}", bDispatched, ToastTitle);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
