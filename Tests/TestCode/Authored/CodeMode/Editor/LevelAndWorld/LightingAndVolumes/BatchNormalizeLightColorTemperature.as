/**
 * @version v1
 * @summary Normalizes color temperatures on lights using Kelvin temperature mode into a consistent cinematic range.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * batch-normalize-light-color-temperature
 */
/**
 * @begin batch-normalize-light-color-temperature
 * @summary Clamps Temperature on active light components with bUseTemperature enabled into 2700K through 6500K with Modify().
 * @topic CodeMode
 */
const float MinKelvin = 2700.0;
const float MaxKelvin = 6500.0;

TArray<ALight> Lights;
GetAllActorsOfClass(Lights);

int32 InspectedWithTemp = 0;
int32 ClampedCount = 0;
FJsonArray Adjusted;

for (int32 Index = 0; Index < Lights.Num(); ++Index)
{
	ALight LightActor = Lights[Index];
	if (LightActor == nullptr)
	{
		continue;
	}

	TArray<ULightComponent> LightComps;
	LightActor.GetComponentsByClass(LightComps);
	for (int32 CompIdx = 0; CompIdx < LightComps.Num(); ++CompIdx)
	{
		ULightComponent LightComp = LightComps[CompIdx];
		if (LightComp == nullptr || !LightComp.bUseTemperature)
		{
			continue;
		}

		InspectedWithTemp += 1;
		float OldTemp = LightComp.Temperature;
		float ClampedTemp = Math::Clamp(OldTemp, MinKelvin, MaxKelvin);
		if (Math::Abs(ClampedTemp - OldTemp) < 1.0)
		{
			continue;
		}

		LightActor.Modify();
		LightComp.Modify();
		LightComp.SetTemperature(ClampedTemp);
		ClampedCount += 1;

		FJsonObject Item;
		Item.SetStringField("actor", LightActor.GetActorNameOrLabel());
		Item.SetNumberField("oldKelvin", OldTemp);
		Item.SetNumberField("newKelvin", ClampedTemp);
		Adjusted.AddObject(Item);
	}
}

Log(f"Normalized {ClampedCount} of {InspectedWithTemp} temperature-enabled lights into [{MinKelvin}K, {MaxKelvin}K].");

FJsonObject Report;
Report.SetNumberField("inspectedTemperatureLights", InspectedWithTemp);
Report.SetNumberField("clampedCount", ClampedCount);
Report.SetNumberField("minKelvin", MinKelvin);
Report.SetNumberField("maxKelvin", MaxKelvin);
Report.SetArrayField("adjustedLights", Adjusted);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
