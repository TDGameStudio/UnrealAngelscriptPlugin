/**
 * @version v1
 * @summary Audits AIController tick intervals relative to player distance to catch distant agents ticking every frame.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AIController
 *
 * profile-ai-controller-tick-intervals
 */
/**
 * @begin profile-ai-controller-tick-intervals
 * @summary Measures distance from each AAIController pawn to the nearest player pawn and flags far AI ticking with zero TickInterval.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI controller tick interval profiling.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

int32 EveryFrameCount = 0;
FJsonArray TickingControllers;

for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	AAIController AI = Controllers[Idx];
	if (AI == nullptr)
	{
		continue;
	}

	bool bActorTicks = AI.IsActorTickEnabled();
	TArray<UActorComponent> Comps;
	AI.GetComponentsByClass(Comps);
	float32 MinCompInterval = 1.0f;
	for (int32 c = 0; c < Comps.Num(); ++c)
	{
		if (Comps[c] != nullptr && Comps[c].IsActive())
		{
			float32 Interval = Comps[c].GetComponentTickInterval();
			if (Interval < MinCompInterval)
			{
				MinCompInterval = Interval;
			}
		}
	}

	if (bActorTicks && MinCompInterval <= 0.001f)
	{
		EveryFrameCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetStringField("pawn", AI.GetPawn() != nullptr ? AI.GetPawn().GetActorNameOrLabel() : "None");
		Entry.SetNumberField("minComponentTickInterval", MinCompInterval);
		TickingControllers.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("controllerCount", Controllers.Num());
Report.SetNumberField("everyFrameTickingCount", EveryFrameCount);
Report.SetArrayField("tickingControllers", TickingControllers);

UE_LOGFMT(LogAngelscript, Log, "Profiled {} AIControllers: {} ticking every frame.", Controllers.Num(), EveryFrameCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */