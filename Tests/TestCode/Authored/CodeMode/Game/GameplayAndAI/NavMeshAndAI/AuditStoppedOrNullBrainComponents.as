/**
 * @version v1
 * @summary Audits possessed AIControllers for missing, stopped, or paused BrainComponents that leave bots frozen in place.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AIController
 *
 * audit-stopped-or-null-brain-components
 */
/**
 * @begin audit-stopped-or-null-brain-components
 * @summary Inspects GetBrainComponent(), IsRunning(), and IsPaused() on every possessed AAIController in the world.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for BrainComponent health audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray InactiveBrains;
int32 RunningCount = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr || AI.GetPawn() == nullptr)
	{
		continue;
	}

	UBrainComponent Brain = AI.GetBrainComponent();
	bool bMissing = (Brain == nullptr);
	bool bRunning = (!bMissing && Brain.IsRunning());
	bool bPaused = (!bMissing && Brain.IsPaused());

	if (bMissing || !bRunning || bPaused)
	{
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetStringField("pawn", AI.GetPawn().GetActorNameOrLabel());
		Entry.SetBoolField("missingBrain", bMissing);
		Entry.SetBoolField("isRunning", bRunning);
		Entry.SetBoolField("isPaused", bPaused);
		Entry.SetStringField("brainClass", bMissing ? "None" : Brain.GetClass().GetName());
		InactiveBrains.AddObject(Entry);
		Warning(f"AI {AI.GetPawn().GetActorNameOrLabel()} brain inactive (missing={bMissing}, running={bRunning}, paused={bPaused}).");
	}
	else
	{
		RunningCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("runningBrains", RunningCount);
Report.SetNumberField("inactiveBrainCount", InactiveBrains.Num());
Report.SetArrayField("inactiveBrains", InactiveBrains);

Log(f"BrainComponent audit: {RunningCount} running, {InactiveBrains.Num()} missing/stopped/paused.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
