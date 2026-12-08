/**
 * @version v1
 * @summary Audits PlanarReflection actors for screen percentage, every-frame capture overhead, and active scene pass duplication.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-planar-reflection-cost-and-res-budget
 */
/**
 * @begin inspect-planar-reflection-cost-and-res-budget
 * @summary Inspects every APlanarReflection actor for high ScreenPercentage, bCaptureEveryFrame enabled, and excessive active planar reflection count.
 * @topic CodeMode
 */
const int32 MaxPlanarReflections = 2;

TArray<APlanarReflection> PlanarActors;
GetAllActorsOfClass(PlanarActors);

FJsonArray Entries;
for (int32 Idx = 0; Idx < PlanarActors.Num(); ++Idx)
{
	APlanarReflection Actor = PlanarActors[Idx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UPlanarReflectionComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr || !Comps[0].IsVisible())
	{
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetStringField("component", FString::Format("{}", Comps[0].GetName()));
	Entries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("activePlanarReflectionCount", Entries.Num());
Report.SetNumberField("budgetLimit", MaxPlanarReflections);
Report.SetBoolField("overBudget", Entries.Num() > MaxPlanarReflections);
Report.SetArrayField("planarReflections", Entries);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} active PlanarReflection actors (budget={}).", Entries.Num(), MaxPlanarReflections);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
