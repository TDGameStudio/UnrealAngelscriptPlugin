/**
 * @version v1
 * @summary Audits exponential height fog actors for duplicate instances and volumetric fog cost parameters.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * validate-exp-height-fog-configuration
 */
/**
 * @begin validate-exp-height-fog-configuration
 * @summary Checks for multiple exponential height fog actors and reads density, start distance, and volumetric fog properties.
 * @topic CodeMode
 */
TArray<AExponentialHeightFog> FogActors;
GetAllActorsOfClass(FogActors);

int32 ActiveFogCount = 0;
int32 VolumetricFogCount = 0;
FJsonArray FogList;

for (int32 Index = 0; Index < FogActors.Num(); ++Index)
{
	AExponentialHeightFog FogActor = FogActors[Index];
	if (FogActor == nullptr || FogActor.IsHidden())
	{
		continue;
	}

	TArray<UExponentialHeightFogComponent> Comps;
	FogActor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		UExponentialHeightFogComponent FogComp = Comps[CompIdx];
		if (FogComp == nullptr || !FogComp.IsVisible())
		{
			continue;
		}

		ActiveFogCount += 1;
		FString FogDensity = CodeMode::Reflection::GetPropertyText(FogComp, "FogDensity");
		FString StartDistance = CodeMode::Reflection::GetPropertyText(FogComp, "StartDistance");
		FString VolumetricEnabled = CodeMode::Reflection::GetPropertyText(FogComp, "bEnableVolumetricFog");
		FString ExtinctionScale = CodeMode::Reflection::GetPropertyText(FogComp, "VolumetricFogExtinctionScale");

		if (VolumetricEnabled == "True")
		{
			VolumetricFogCount += 1;
		}

		FJsonObject Item;
		Item.SetStringField("actor", FogActor.GetActorNameOrLabel());
		Item.SetStringField("fogDensity", FogDensity);
		Item.SetStringField("startDistance", StartDistance);
		Item.SetStringField("volumetricFogEnabled", VolumetricEnabled);
		Item.SetStringField("volumetricExtinctionScale", ExtinctionScale);
		FogList.AddObject(Item);
	}
}

bool bHasDuplicateFog = ActiveFogCount > 1;
if (bHasDuplicateFog)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} active ExponentialHeightFog actors; multiple fog actors compete in the same scene.", ActiveFogCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} active ExponentialHeightFog actor ({} with volumetric fog enabled).", ActiveFogCount, VolumetricFogCount);
}

FJsonObject Report;
Report.SetNumberField("activeFogActors", ActiveFogCount);
Report.SetNumberField("volumetricFogCount", VolumetricFogCount);
Report.SetBoolField("hasDuplicateFog", bHasDuplicateFog);
Report.SetArrayField("fogActors", FogList);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
