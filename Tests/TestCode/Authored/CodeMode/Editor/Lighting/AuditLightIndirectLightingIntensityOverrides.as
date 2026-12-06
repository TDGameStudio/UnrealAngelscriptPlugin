/**
 * @version v1
 * @summary Audits light components for extreme indirect lighting or volumetric scattering intensity multipliers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-light-indirect-lighting-intensity-overrides
 */
/**
 * @begin audit-light-indirect-lighting-intensity-overrides
 * @summary Scans all active light components and flags IndirectLightingIntensity or VolumetricScatteringIntensity spikes above safe bounds.
 * @topic CodeMode
 */
const float MaxIndirectMultiplier = 3.0;
const float MaxVolumetricMultiplier = 4.0;

TArray<ALight> Lights;
GetAllActorsOfClass(Lights);

int32 ScannedComps = 0;
int32 HighIndirectCount = 0;
int32 HighVolumetricCount = 0;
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

		ScannedComps += 1;
		bool bHighIndirect = LightComp.IndirectLightingIntensity > MaxIndirectMultiplier;
		bool bHighVolumetric = LightComp.VolumetricScatteringIntensity > MaxVolumetricMultiplier;

		if (bHighIndirect)
		{
			HighIndirectCount += 1;
		}
		if (bHighVolumetric)
		{
			HighVolumetricCount += 1;
		}

		if (bHighIndirect || bHighVolumetric)
		{
			FJsonObject Item;
			Item.SetStringField("actor", LightActor.GetActorNameOrLabel());
			Item.SetNumberField("indirectLightingIntensity", LightComp.IndirectLightingIntensity);
			Item.SetNumberField("volumetricScatteringIntensity", LightComp.VolumetricScatteringIntensity);
			Item.SetBoolField("exceedsIndirectLimit", bHighIndirect);
			Item.SetBoolField("exceedsVolumetricLimit", bHighVolumetric);
			FlaggedLights.AddObject(Item);
		}
	}
}

Log(f"Scanned {ScannedComps} lights: {HighIndirectCount} high indirect, {HighVolumetricCount} high volumetric scattering.");

FJsonObject Report;
Report.SetNumberField("scannedLightComponents", ScannedComps);
Report.SetNumberField("highIndirectCount", HighIndirectCount);
Report.SetNumberField("highVolumetricCount", HighVolumetricCount);
Report.SetArrayField("flaggedLights", FlaggedLights);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
