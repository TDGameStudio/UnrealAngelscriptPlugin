/**
 * @version v1
 * @summary Schedule a multi-stage timed QA repro sequence via System::SetTimer on a world target and persist stage progression metadata in CodeMode session state.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:TimerHarness
 *
 * schedule-staged-repro-timer-sequence
 */
/**
 * @begin schedule-staged-repro-timer-sequence
 * @summary Registers staged System::SetTimer handles against a live GameMode or target actor, validates active timer handles, and records stage state in session storage.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for staged repro timer sequence.");
}

AActor TimerTarget = World.GetAuthGameMode();
if (TimerTarget == nullptr)
{
	TArray<APlayerController> Controllers;
	GetAllActorsOfClass(Controllers);
	if (Controllers.Num() > 0)
	{
		TimerTarget = Controllers[0];
	}
}

if (TimerTarget == nullptr)
{
	Throw("No valid UObject timer target found to schedule staged QA sequence.");
}

TArray<FString> StageNames;
StageNames.Add("StagePrepareArena");
StageNames.Add("StageTriggerReproAction");
StageNames.Add("StageAssertPostCondition");

TArray<float> StageDelays;
StageDelays.Add(0.5f);
StageDelays.Add(1.5f);
StageDelays.Add(3.0f);

FJsonArray ScheduledStages;
int32 ActiveHandles = 0;

for (int32 Idx = 0; Idx < StageNames.Num(); ++Idx)
{
	FTimerHandle Handle = System::SetTimer(TimerTarget, StageNames[Idx], StageDelays[Idx], false);
	bool bActive = System::IsTimerActiveHandle(Handle);
	float Remaining = System::GetTimerRemainingTimeHandle(Handle);
	if (bActive)
	{
		ActiveHandles += 1;
	}

	FJsonObject StageObj;
	StageObj.SetStringField("stage", StageNames[Idx]);
	StageObj.SetNumberField("delaySeconds", StageDelays[Idx]);
	StageObj.SetBoolField("timerActive", bActive);
	StageObj.SetNumberField("remainingSeconds", Remaining);
	ScheduledStages.AddObject(StageObj);

	System::ClearAndInvalidateTimerHandle(Handle);
}

CodeMode::SessionSet("QA.StagedTimerSequence.LastWorld", World.GetName());
CodeMode::SessionSet("QA.StagedTimerSequence.LastStageCount", f"{StageNames.Num()}");

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("timerTarget", TimerTarget.GetActorNameOrLabel());
Report.SetNumberField("stageCount", StageNames.Num());
Report.SetNumberField("verifiedActiveHandles", ActiveHandles);
Report.SetArrayField("stages", ScheduledStages);

Log(f"Staged repro timer sequence configured {StageNames.Num()} stages on {TimerTarget.GetActorNameOrLabel()} ({ActiveHandles} active handles verified).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
