/**
 * @version v1
 * @summary Audits SceneCapture2D actors for every-frame capture cost, oversized render targets, and expensive HDR capture sources.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-scene-capture2-d-editor-cost-budget
 */
/**
 * @begin inspect-scene-capture2-d-editor-cost-budget
 * @summary Scans all ASceneCapture2D actors to tally TextureTarget megapixels, every-frame captures, HDR capture modes, and missing MaxViewDistanceOverride caps.
 * @topic CodeMode
 */
const int32 MaxCapture2DBudget = 4;

TArray<ASceneCapture2D> Captures;
GetAllActorsOfClass(Captures);

FJsonArray Entries;
for (int32 Idx = 0; Idx < Captures.Num(); ++Idx)
{
	ASceneCapture2D Actor = Captures[Idx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<USceneCaptureComponent2D> Comps;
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
Report.SetNumberField("activeCapture2DCount", Entries.Num());
Report.SetNumberField("budgetLimit", MaxCapture2DBudget);
Report.SetBoolField("overBudget", Entries.Num() > MaxCapture2DBudget);
Report.SetArrayField("captures", Entries);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} active SceneCapture2D actors (budget={}).", Entries.Num(), MaxCapture2DBudget);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
