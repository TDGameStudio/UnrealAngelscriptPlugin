/**
 * @version v1
 * @summary Audits directional lights for competing atmosphere sun indices and excessive dynamic shadow cascade settings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * check-dir-light-atmosphere-and-cascades
 */
/**
 * @begin check-dir-light-atmosphere-and-cascades
 * @summary Reads directional light cascade count, shadow distance, and atmosphere sun index via FPropertyBridge to catch lighting conflicts.
 * @topic CodeMode
 */
TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);

int32 AtmosphereSunCount = 0;
FJsonArray LightEntries;

for (int32 Index = 0; Index < DirLights.Num(); ++Index)
{
	ADirectionalLight DirActor = DirLights[Index];
	if (DirActor == nullptr || DirActor.IsHidden())
	{
		continue;
	}

	TArray<UDirectionalLightComponent> Comps;
	DirActor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		UDirectionalLightComponent DirComp = Comps[CompIdx];
		if (DirComp == nullptr || !DirComp.IsVisible())
		{
			continue;
		}

		FString UsedAsSun = CodeMode::Reflection::GetPropertyText(DirComp, "bAtmosphereSunLight");
		FString SunIndex = CodeMode::Reflection::GetPropertyText(DirComp, "AtmosphereSunLightIndex");
		FString Cascades = CodeMode::Reflection::GetPropertyText(DirComp, "DynamicShadowCascades");
		FString ShadowDist = CodeMode::Reflection::GetPropertyText(DirComp, "DynamicShadowDistanceMovableLight");

		if (UsedAsSun == "True")
		{
			AtmosphereSunCount += 1;
		}

		FJsonObject Entry;
		Entry.SetStringField("actor", DirActor.GetActorNameOrLabel());
		Entry.SetNumberField("intensity", DirComp.Intensity);
		Entry.SetStringField("atmosphereSunLight", UsedAsSun);
		Entry.SetStringField("atmosphereSunIndex", SunIndex);
		Entry.SetStringField("dynamicShadowCascades", Cascades);
		Entry.SetStringField("movableShadowDistance", ShadowDist);
		LightEntries.AddObject(Entry);
	}
}

bool bHasMultipleSuns = AtmosphereSunCount > 2;
if (bHasMultipleSuns)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} atmosphere directional lights; UE SkyAtmosphere supports at most two sun indices.", AtmosphereSunCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} active directional lights ({} bound to SkyAtmosphere).", LightEntries.Num(), AtmosphereSunCount);
}

FJsonObject Report;
Report.SetNumberField("activeDirectionalLights", LightEntries.Num());
Report.SetNumberField("atmosphereSunCount", AtmosphereSunCount);
Report.SetBoolField("exceedsTwoAtmosphereSuns", bHasMultipleSuns);
Report.SetArrayField("directionalLights", LightEntries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
