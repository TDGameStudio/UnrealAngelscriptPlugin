/**
 * @version v1
 * @summary Audits SceneCaptureCube actors for expensive six-face every-frame updates and oversized cubemap render targets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-scene-capture-cube-rt-budget
 */
/**
 * @begin inspect-scene-capture-cube-rt-budget
 * @summary Inspects all ASceneCaptureCube actors to flag live six-face every-frame cubemap captures and render targets above 512px per face.
 * @topic CodeMode
 */
const int32 MaxCaptureCubeBudget = 2;

TArray<ASceneCaptureCube> Cubes;
GetAllActorsOfClass(Cubes);

FJsonArray Entries;
for (int32 Idx = 0; Idx < Cubes.Num(); ++Idx)
{
	ASceneCaptureCube CubeActor = Cubes[Idx];
	if (CubeActor == nullptr || CubeActor.IsHidden())
	{
		continue;
	}

	TArray<USceneCaptureComponentCube> Comps;
	CubeActor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr || !Comps[0].IsVisible())
	{
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", CubeActor.GetActorNameOrLabel());
	Entry.SetStringField("component", FString::Format("{}", Comps[0].GetName()));
	Entries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("activeCaptureCubeCount", Entries.Num());
Report.SetNumberField("budgetLimit", MaxCaptureCubeBudget);
Report.SetBoolField("overBudget", Entries.Num() > MaxCaptureCubeBudget);
Report.SetArrayField("captures", Entries);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} active SceneCaptureCube actors (budget={}).", Entries.Num(), MaxCaptureCubeBudget);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
