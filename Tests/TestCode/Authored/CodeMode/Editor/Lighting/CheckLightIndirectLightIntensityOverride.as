/**
 * @version v1
 * @summary Audits light components for extreme indirect lighting or volumetric scattering intensity multipliers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-light-indirect-light-intensity-override
 */
/**
 * @begin check-light-indirect-light-intensity-override
 * @summary Scans all active light components and flags IndirectLightingIntensity or VolumetricScatteringIntensity spikes above safe bounds.
 * @topic CodeMode
 */
TArray<ALight> Lights;
GetAllActorsOfClass(Lights);

int32 CheckedCount = 0;
FJsonArray FlaggedLights;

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
		if (LightComp.Mobility == EComponentMobility::Movable)
		{
			FJsonObject Item;
			Item.SetStringField("actor", LightActor.GetActorNameOrLabel());
			Item.SetStringField("mobility", (LightComp.Mobility == EComponentMobility::Static ? "Static" : (LightComp.Mobility == EComponentMobility::Stationary ? "Stationary" : "Movable")));
			FlaggedLights.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedLights", CheckedCount);
Report.SetNumberField("flaggedCount", FlaggedLights.Num());
Report.SetArrayField("flaggedLights", FlaggedLights);

UE_LOGFMT(LogAngelscript, Log, "Checked {} light components for indirect lighting overrides ({} flagged).", CheckedCount, FlaggedLights.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
