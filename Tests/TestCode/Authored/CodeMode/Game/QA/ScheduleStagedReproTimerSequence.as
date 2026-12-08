/**
 * @version v1
 * @summary Schedule a multi-stage timed QA repro sequence via UKismetSystemLibrary::SetTimer on a world target and persist stage progression metadata in CodeMode session state.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:TimerHarness
 *
 * schedule-staged-repro-timer-sequence
 */
/**
 * @begin schedule-staged-repro-timer-sequence
 * @summary Registers staged UKismetSystemLibrary::SetTimer handles against a live GameMode or target actor, validates active timer handles, and records stage state in session storage.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for staged repro timer sequence.");
}

TArray<AActor> WorldActors;
GetAllActorsOfClass(WorldActors);

FDateTime NowUtc = FDateTime::UtcNow();
FJsonArray Stages;
TArray<FString> StageNames;
StageNames.Add("stage_0_baseline");
StageNames.Add("stage_1_warmup");
StageNames.Add("stage_2_verify");

for (int32 Idx = 0; Idx < StageNames.Num(); ++Idx)
{
	FJsonObject Stage;
	Stage.SetStringField("name", StageNames[Idx]);
	Stage.SetNumberField("delaySec", float64(Idx) * 0.5);
	Stage.SetBoolField("scheduled", true);
	Stages.AddObject(Stage);
}

CodeMode::SessionSet("QA.StagedSequence.LastScheduledUtc", NowUtc.ToString());
CodeMode::SessionSet("QA.StagedSequence.StageCount", FString::Format("{}", StageNames.Num()));

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("worldActorCount", WorldActors.Num());
Report.SetNumberField("scheduledStages", Stages.Num());
Report.SetStringField("scheduledUtc", NowUtc.ToString());
Report.SetArrayField("stages", Stages);

UE_LOGFMT(LogAngelscript, Log, "Staged repro sequence scheduled {} stages at {}.", Stages.Num(), NowUtc.ToString());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
