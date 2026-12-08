/**
 * @version v1
 * @summary Captures or compares current UClass and AActor subclass counts against a prior CodeMode Session baseline to detect post-reload class drift.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SessionScratchpad
 *
 * compare-class-count-to-session-baseline
 */
/**
 * @begin compare-class-count-to-session-baseline
 * @summary Stores initial reflection counts in CodeMode Session on turn one and reports exact class count deltas on subsequent turns.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

TArray<UClass> AllRegistered_ActorClasses;
UClass::GetAllClasses(AllRegistered_ActorClasses);
TArray<UClass> ActorClasses;
for (int32 SubIdx = 0; SubIdx < AllRegistered_ActorClasses.Num(); ++SubIdx)
{
	UClass Candidate = AllRegistered_ActorClasses[SubIdx];
	if (Candidate != nullptr && Candidate.IsChildOf(AActor::StaticClass()))
	{
		ActorClasses.Add(Candidate);
	}
}

int32 CurrentTotal = AllClasses.Num();
int32 CurrentActors = ActorClasses.Num();

bool bHadBaseline = CodeMode::SessionHas("baseline_total_classes") && CodeMode::SessionHas("baseline_actor_classes");
int32 BaselineTotal = CurrentTotal;
int32 BaselineActors = CurrentActors;

if (bHadBaseline)
{
	FJsonObject TotalObj;
	TotalObj.LoadFromString("{\"v\":" + CodeMode::SessionGet("baseline_total_classes") + "}");
	FJsonObject ActorObj;
	ActorObj.LoadFromString("{\"v\":" + CodeMode::SessionGet("baseline_actor_classes") + "}");
	BaselineTotal = int32(TotalObj.GetNumberField("v"));
	BaselineActors = int32(ActorObj.GetNumberField("v"));
}
else
{
	CodeMode::SessionSet("baseline_total_classes", FString::Format("{}", CurrentTotal));
	CodeMode::SessionSet("baseline_actor_classes", FString::Format("{}", CurrentActors));
}

int32 DeltaTotal = CurrentTotal - BaselineTotal;
int32 DeltaActors = CurrentActors - BaselineActors;

if (bHadBaseline && (DeltaTotal != 0 || DeltaActors != 0))
{
	UE_LOGFMT(LogAngelscript, Warning, "Reflection class count drifted from session baseline (totalDelta={}, actorDelta={}).", DeltaTotal, DeltaActors);
}

FJsonObject Report;
Report.SetBoolField("comparedAgainstBaseline", bHadBaseline);
Report.SetNumberField("baselineTotalClasses", BaselineTotal);
Report.SetNumberField("currentTotalClasses", CurrentTotal);
Report.SetNumberField("deltaTotalClasses", DeltaTotal);
Report.SetNumberField("baselineActorClasses", BaselineActors);
Report.SetNumberField("currentActorClasses", CurrentActors);
Report.SetNumberField("deltaActorClasses", DeltaActors);

UE_LOGFMT(LogAngelscript, Log, "Class baseline check: total={} (delta={}), actors={} (delta={}).", CurrentTotal, DeltaTotal, CurrentActors, DeltaActors);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
