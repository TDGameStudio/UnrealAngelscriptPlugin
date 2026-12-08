/**
 * @version v1
 * @summary Audit active AnimInstance parallel evaluation worker threads, main-thread fallbacks, and montage blending overhead.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 * @topic Cap:AnimAudioNiagara
 *
 * profile-anim-eval-worker-contention
 */
/**
 * @begin profile-anim-eval-worker-contention
 * @summary Inspects live UAnimInstance parallel update eligibility and active montage slot stacks to catch game-thread animation bottlenecks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AnimInstance parallel evaluation audit.");
}

auto EvalStats = AnimBudgetDebug::GetParallelAnimEvalStats(World);
int32 MainThreadFallbackCount = 0;
int32 HighMontageBlendCount = 0;
FJsonArray FallbackSamples;

for (int32 Idx = 0; Idx < EvalStats.Instances.Num(); ++Idx)
{
	auto Inst = EvalStats.Instances[Idx];
	if (!Inst.bExecutedOnWorkerThread)
	{
		MainThreadFallbackCount += 1;
		if (FallbackSamples.Num() < 25)
		{
			FJsonObject Item;
			Item.SetStringField("actorName", Inst.ActorName);
			Item.SetStringField("animClass", Inst.AnimInstanceClassName);
			Item.SetStringField("fallbackReason", Inst.MainThreadFallbackReason);
			Item.SetNumberField("activeMontageCount", Inst.ActiveMontageCount);
			Item.SetNumberField("evalTimeUs", Inst.EvalTimeUs);
			FallbackSamples.AddObject(Item);
		}
	}

	if (Inst.ActiveMontageCount >= 3)
	{
		HighMontageBlendCount += 1;
	}
}

float64 WorkerPct = EvalStats.Instances.Num() > 0
	? (float64(EvalStats.Instances.Num() - MainThreadFallbackCount) / float64(EvalStats.Instances.Num())) * 100.0
	: 100.0;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("activeAnimInstances", EvalStats.Instances.Num());
Report.SetNumberField("workerThreadEvalPct", WorkerPct);
Report.SetNumberField("mainThreadFallbackCount", MainThreadFallbackCount);
Report.SetNumberField("highMontageBlendCount", HighMontageBlendCount);
Report.SetNumberField("totalParallelWaitGameThreadMs", EvalStats.GameThreadWaitForAnimWorkersMs);
Report.SetArrayField("mainThreadFallbackSamples", FallbackSamples);

UE_LOGFMT(LogAngelscript, Log, "Parallel AnimEval audit: {}% on worker threads, {} game-thread fallbacks, wait={}ms.", WorkerPct, MainThreadFallbackCount, EvalStats.GameThreadWaitForAnimWorkersMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
