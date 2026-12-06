/**
 * @version v1
 * @summary Captures or compares current UClass and AActor subclass counts against a prior CodeMode Session baseline to detect post-reload class drift.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:SessionScratchpad
 *
 * compare-current-class-count-against-session-baseline
 */
/**
 * @begin compare-current-class-count-against-session-baseline
 * @summary Stores initial reflection counts in CodeMode Session on turn one and reports exact class count deltas on subsequent turns.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

TArray<UClass> ActorClasses;
UClass::GetAllSubclassesOf(AActor::StaticClass(), ActorClasses);

int32 CurrentTotal = AllClasses.Num();
int32 CurrentActors = ActorClasses.Num();

bool bHadBaseline = CodeMode::SessionHas("baseline_total_classes") && CodeMode::SessionHas("baseline_actor_classes");
int32 BaselineTotal = CurrentTotal;
int32 BaselineActors = CurrentActors;

if (bHadBaseline)
{
	BaselineTotal = String::Conv_StringToInt(CodeMode::SessionGet("baseline_total_classes"));
	BaselineActors = String::Conv_StringToInt(CodeMode::SessionGet("baseline_actor_classes"));
}
else
{
	CodeMode::SessionSet("baseline_total_classes", f"{CurrentTotal}");
	CodeMode::SessionSet("baseline_actor_classes", f"{CurrentActors}");
}

int32 DeltaTotal = CurrentTotal - BaselineTotal;
int32 DeltaActors = CurrentActors - BaselineActors;

if (bHadBaseline && (DeltaTotal != 0 || DeltaActors != 0))
{
	Warning(f"Reflection class count drifted from session baseline (totalDelta={DeltaTotal}, actorDelta={DeltaActors}).");
}

FJsonObject Report;
Report.SetBoolField("comparedAgainstBaseline", bHadBaseline);
Report.SetNumberField("baselineTotalClasses", BaselineTotal);
Report.SetNumberField("currentTotalClasses", CurrentTotal);
Report.SetNumberField("deltaTotalClasses", DeltaTotal);
Report.SetNumberField("baselineActorClasses", BaselineActors);
Report.SetNumberField("currentActorClasses", CurrentActors);
Report.SetNumberField("deltaActorClasses", DeltaActors);

Log(f"Class baseline check: total={CurrentTotal} (delta={DeltaTotal}), actors={CurrentActors} (delta={DeltaActors}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
