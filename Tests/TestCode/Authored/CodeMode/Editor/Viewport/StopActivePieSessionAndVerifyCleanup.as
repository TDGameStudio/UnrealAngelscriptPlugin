/**
 * @version v1
 * @summary Requests termination of any active PIE session and audits GEngine world contexts for lingering PIE world references.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * stop-active-pie-session-and-verify-cleanup
 */
/**
 * @begin stop-active-pie-session-and-verify-cleanup
 * @summary Checks GEditor->IsPlaySessionInProgress, invokes RequestEndPlayMap when active, and counts remaining PIE contexts in GEngine.
 * @topic CodeMode
 */
bool bWasPlaying = EditorPie::IsPlaySessionInProgress();
bool bEndRequested = false;

if (bWasPlaying)
{
	EditorPie::RequestEndPlayMap();
	bEndRequested = true;
}

TArray<FWorldContext> Contexts = Engine::GetWorldContexts();
int32 RemainingPieContexts = 0;
for (int32 Index = 0; Index < Contexts.Num(); ++Index)
{
	if (Contexts[Index].WorldType == EWorldType::PIE)
	{
		RemainingPieContexts += 1;
	}
}

FJsonObject Report;
Report.SetBoolField("wasPlaying", bWasPlaying);
Report.SetBoolField("endPlayRequested", bEndRequested);
Report.SetNumberField("totalWorldContexts", Contexts.Num());
Report.SetNumberField("remainingPieContexts", RemainingPieContexts);

if (bEndRequested)
{
	UE_LOGFMT(LogAngelscript, Log, "Requested PIE shutdown; {} PIE context(s) pending end-of-frame teardown.", RemainingPieContexts);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No active PIE session was running; shutdown skipped.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
