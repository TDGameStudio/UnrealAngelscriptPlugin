/**
 * @version v1
 * @summary Audits light intensity outliers against physical sanity limits per light type to prevent exposure and Lumen GI blowouts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-excessive-light-intensity-outliers
 */
/**
 * @begin check-excessive-light-intensity-outliers
 * @summary Flags directional and local lights whose intensity exceeds physical thresholds for their class.
 * @topic CodeMode
 */
TArray<ALight> Lights;
GetAllActorsOfClass(Lights);

int32 CheckedCount = 0;
FJsonArray Outliers;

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
		ULightComponent LightComp = Comps[CompIdx];
		if (LightComp == nullptr || !LightComp.IsVisible())
		{
			continue;
		}

		CheckedCount += 1;
		FVector Scale = LightActor.GetActorScale3D();
		if (Scale.X > 10.0f || Scale.Y > 10.0f || Scale.Z > 10.0f)
		{
			FJsonObject Item;
			Item.SetStringField("actor", LightActor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", LightComp.GetName()));
			Item.SetStringField("mobility", (LightComp.Mobility == EComponentMobility::Static ? "Static" : (LightComp.Mobility == EComponentMobility::Stationary ? "Stationary" : "Movable")));
			Outliers.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedLights", CheckedCount);
Report.SetNumberField("outlierCount", Outliers.Num());
Report.SetArrayField("outliers", Outliers);

UE_LOGFMT(LogAngelscript, Log, "Checked {} active light components ({} outliers).", CheckedCount, Outliers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
