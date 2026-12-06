/**
 * @version v1
 * @summary Audits runtime AExponentialHeightFog actors for extreme fog density, negative start distance, and blindout hazards during weather transitions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:LightingAndVolumes
 *
 * audit-exponential-height-fog-runtime-density-and-clamping
 */
/**
 * @begin audit-exponential-height-fog-runtime-density-and-clamping
 * @summary Inspects UExponentialHeightFogComponent density, opacity, and start distance at runtime to detect fog blindouts or duplicate fog actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for runtime height fog audit.");
}

const float32 MaxSafeFogDensity = 0.25f;
TArray<AExponentialHeightFog> FogActors;
GetAllActorsOfClass(FogActors);

int32 ActiveFogCount = 0;
int32 AnomalyCount = 0;
FJsonArray Anomalies;

for (int32 Idx = 0; Idx < FogActors.Num(); ++Idx)
{
	AExponentialHeightFog FogActor = FogActors[Idx];
	if (FogActor == nullptr)
	{
		continue;
	}

	UExponentialHeightFogComponent Comp = FogActor.GetComponentByClass(UExponentialHeightFogComponent::StaticClass());
	if (Comp == nullptr || !Comp.IsVisible())
	{
		continue;
	}

	ActiveFogCount += 1;
	FJsonArray Issues;

	if (Comp.FogDensity < 0.0f || Comp.FogDensity > MaxSafeFogDensity)
	{
		Issues.AddString("fog-density-outside-playable-visibility-range");
	}
	if (Comp.StartDistance < 0.0f)
	{
		Issues.AddString("negative-fog-start-distance");
	}
	if (Comp.FogMaxOpacity <= 0.0f && Comp.FogDensity > 0.01f)
	{
		Issues.AddString("nonzero-fog-density-with-zero-max-opacity");
	}

	if (Issues.Num() > 0)
	{
		AnomalyCount += 1;
		FJsonObject Item;
		Item.SetStringField("fogActor", FogActor.GetActorNameOrLabel());
		Item.SetNumberField("fogDensity", Comp.FogDensity);
		Item.SetNumberField("fogMaxOpacity", Comp.FogMaxOpacity);
		Item.SetNumberField("startDistance", Comp.StartDistance);
		Item.SetBoolField("volumetricFogEnabled", Comp.bEnableVolumetricFog);
		Item.SetArrayField("issues", Issues);
		Anomalies.AddObject(Item);
	}
}

bool bDuplicateActiveFog = ActiveFogCount > 1;
FJsonObject Report;
Report.SetNumberField("totalFogActors", FogActors.Num());
Report.SetNumberField("activeFogActors", ActiveFogCount);
Report.SetBoolField("duplicateActiveFog", bDuplicateActiveFog);
Report.SetNumberField("anomalyCount", AnomalyCount);
Report.SetArrayField("anomalies", Anomalies);

Log(f"Runtime height fog audit: {ActiveFogCount} active fog actors, {AnomalyCount} density/clamping warnings.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
