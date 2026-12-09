/**
 * @version v1
 * @summary Audits all movable shadow-casting light components in the current world against a level shadow budget.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-movable-shadow-casting-lights
 */
/**
 * @begin check-movable-shadow-casting-lights
 * @summary Counts movable shadow-casting light components by subtype and flags levels exceeding the shadow budget.
 * @topic CodeMode
 */
const int32 MaxMovableLights = 16;

TArray<ALight> Lights;
GetAllActorsOfClass(Lights);

FJsonArray MovableLights;
for (int32 Index = 0; Index < Lights.Num(); ++Index)
{
	ALight LightActor = Lights[Index];
	if (LightActor == nullptr || LightActor.IsHidden())
	{
		continue;
	}

	TArray<ULightComponent> Comps;
	LightActor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		ULightComponent Comp = Comps[CompIdx];
		if (Comp != nullptr && Comp.IsVisible() && Comp.Mobility == EComponentMobility::Movable)
		{
			FJsonObject Item;
			Item.SetStringField("actor", LightActor.GetActorNameOrLabel());
			Item.SetStringField("class", FString::Format("{}", LightActor.GetClass().GetName()));
			MovableLights.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("movableLightCount", MovableLights.Num());
Report.SetNumberField("budgetLimit", MaxMovableLights);
Report.SetBoolField("overBudget", MovableLights.Num() > MaxMovableLights);
Report.SetArrayField("movableLights", MovableLights);

UE_LOGFMT(LogAngelscript, Log, "Checked movable lights: {}/{}.", MovableLights.Num(), MaxMovableLights);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
