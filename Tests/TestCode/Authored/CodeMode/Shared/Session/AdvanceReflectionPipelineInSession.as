/**
 * @version v1
 * @summary Advances a stateful multi-turn reflection discovery pipeline across init, actor scan, component scan, and completion stages via CodeMode Session.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SessionScratchpad
 *
 * advance-reflection-pipeline-in-session
 */
/**
 * @begin advance-reflection-pipeline-in-session
 * @summary Reads the current pipeline stage from CodeMode::SessionGet, runs the stage's reflection query, and persists the next stage name.
 * @topic CodeMode
 */
FString StageKey = "reflection_pipeline_stage";
FString CurrentStage = CodeMode::SessionHas(StageKey) ? CodeMode::SessionGet(StageKey) : "init";
FString NextStage = "done";
int32 StageMetric = 0;

if (CurrentStage == "init")
{
	TArray<UClass> AllClasses;
	UClass::GetAllClasses(AllClasses);
	StageMetric = AllClasses.Num();
	CodeMode::SessionSet("pipeline_total_classes", FString::Format("{}", StageMetric));
	NextStage = "scan_actors";
}
else if (CurrentStage == "scan_actors")
{
	TArray<UClass> AllClasses;
	UClass::GetAllClasses(AllClasses);
	TArray<UClass> ActorClasses;
	for (int32 Idx = 0; Idx < AllClasses.Num(); ++Idx)
	{
		if (AllClasses[Idx] != nullptr && AllClasses[Idx].IsChildOf(AActor::StaticClass())) { ActorClasses.Add(AllClasses[Idx]); }
	}
	StageMetric = ActorClasses.Num();
	CodeMode::SessionSet("pipeline_actor_classes", FString::Format("{}", StageMetric));
	NextStage = "scan_components";
}
else if (CurrentStage == "scan_components")
{
	TArray<UClass> AllClasses;
	UClass::GetAllClasses(AllClasses);
	TArray<UClass> CompClasses;
	for (int32 Idx = 0; Idx < AllClasses.Num(); ++Idx)
	{
		if (AllClasses[Idx] != nullptr && AllClasses[Idx].IsChildOf(UActorComponent::StaticClass())) { CompClasses.Add(AllClasses[Idx]); }
	}
	StageMetric = CompClasses.Num();
	CodeMode::SessionSet("pipeline_component_classes", FString::Format("{}", StageMetric));
	NextStage = "done";
}

if (NextStage == "done")
{
	CodeMode::SessionSet(StageKey, "done");
}
else
{
	CodeMode::SessionSet(StageKey, NextStage);
}

FJsonObject Report;
Report.SetStringField("executedStage", CurrentStage);
Report.SetStringField("nextStage", NextStage);
Report.SetNumberField("stageMetric", StageMetric);
Report.SetBoolField("pipelineComplete", NextStage == "done");

UE_LOGFMT(LogAngelscript, Log, "Advanced reflection pipeline from '{}' to '{}' (metric={}).", CurrentStage, NextStage, StageMetric);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
