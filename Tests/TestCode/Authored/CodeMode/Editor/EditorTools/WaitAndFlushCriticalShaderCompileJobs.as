/**
 * @version v1
 * @summary Flushes pending shader compilation jobs inside a cancellable FScopedSlowTask before starting automated visual verification or PIE.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * wait-and-flush-critical-shader-compile-jobs
 */
/**
 * @begin wait-and-flush-critical-shader-compile-jobs
 * @summary Drives FShaderCompilingManager::ProcessAsyncResults under a bounded FScopedSlowTask until the shader queue drains or the user cancels.
 * @topic CodeMode
 */
int32 InitialRemaining = ShaderCompilingManager::GetNumRemainingJobs();
int32 MaxPollIterations = 200;
int32 IterationsRun = 0;
bool bCancelled = false;

if (InitialRemaining > 0)
{
	FScopedSlowTask SlowTask(float32(InitialRemaining), "Flushing critical shader compile jobs...");
	SlowTask.MakeDialog(true);

	int32 PreviousRemaining = InitialRemaining;
	while (ShaderCompilingManager::GetNumRemainingJobs() > 0 && IterationsRun < MaxPollIterations)
	{
		if (SlowTask.ShouldCancel())
		{
			bCancelled = true;
			UE_LOGFMT(LogAngelscript, Warning, "Shader flush cancelled by user request.");
			break;
		}

		ShaderCompilingManager::ProcessAsyncResults(true, false);
		int32 CurrentRemaining = ShaderCompilingManager::GetNumRemainingJobs();
		int32 CompletedDelta = FMath::Max(0, PreviousRemaining - CurrentRemaining);
		if (CompletedDelta > 0)
		{
			SlowTask.EnterProgressFrame(float32(CompletedDelta), FString::Format("Remaining shader jobs: {}", CurrentRemaining));
			PreviousRemaining = CurrentRemaining;
		}
		IterationsRun += 1;
	}
}

int32 FinalRemaining = ShaderCompilingManager::GetNumRemainingJobs();

FJsonObject Report;
Report.SetNumberField("initialRemaining", InitialRemaining);
Report.SetNumberField("finalRemaining", FinalRemaining);
Report.SetNumberField("completedJobs", FMath::Max(0, InitialRemaining - FinalRemaining));
Report.SetNumberField("pollIterations", IterationsRun);
Report.SetBoolField("cancelled", bCancelled);
Report.SetBoolField("fullyFlushed", FinalRemaining == 0);

UE_LOGFMT(LogAngelscript, Log, "Shader flush finished: {} -> {} remaining jobs (cancelled={}).", InitialRemaining, FinalRemaining, bCancelled);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
