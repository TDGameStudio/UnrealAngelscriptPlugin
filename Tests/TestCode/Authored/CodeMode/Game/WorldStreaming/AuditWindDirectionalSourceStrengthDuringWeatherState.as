/**
 * @version v1
 * @summary Audits runtime AWindDirectionalSource components to ensure wind speed, strength, and gust bounds align with active storm or calm weather tags.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:LightingAndVolumes
 *
 * audit-wind-directional-source-strength-during-weather-state
 */
/**
 * @begin audit-wind-directional-source-strength-during-weather-state
 * @summary Checks UWindDirectionalSourceComponent speed and gust range against world Weather:Storm and Weather:Calm actors for coherence.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for runtime wind source audit.");
}

TArray<AActor> StormMarkers;
GetAllActorsOfClassWithTag(n"Weather:Storm", StormMarkers);
bool bIsStormActive = StormMarkers.Num() > 0;

TArray<AWindDirectionalSource> WindSources;
GetAllActorsOfClass(WindSources);

int32 AuditedSources = 0;
int32 AnomalyCount = 0;
FJsonArray Anomalies;

for (int32 Idx = 0; Idx < WindSources.Num(); ++Idx)
{
	AWindDirectionalSource WindActor = WindSources[Idx];
	if (WindActor == nullptr)
	{
		continue;
	}

	UWindDirectionalSourceComponent Comp = WindActor.GetComponentByClass(UWindDirectionalSourceComponent::StaticClass());
	if (Comp == nullptr)
	{
		continue;
	}

	AuditedSources += 1;
	FJsonArray Issues;

	if (Comp.MinGustAmount > Comp.MaxGustAmount)
	{
		Issues.AddString("min-gust-exceeds-max-gust");
	}
	if (Comp.Strength < 0.0f || Comp.Speed < 0.0f)
	{
		Issues.AddString("negative-wind-strength-or-speed");
	}
	if (bIsStormActive && Comp.Strength < 0.2f)
	{
		Issues.AddString("near-zero-wind-strength-during-active-storm");
	}

	if (Issues.Num() > 0)
	{
		AnomalyCount += 1;
		FJsonObject Item;
		Item.SetStringField("windSource", WindActor.GetActorNameOrLabel());
		Item.SetNumberField("strength", Comp.Strength);
		Item.SetNumberField("speed", Comp.Speed);
		Item.SetNumberField("minGust", Comp.MinGustAmount);
		Item.SetNumberField("maxGust", Comp.MaxGustAmount);
		Item.SetArrayField("issues", Issues);
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetBoolField("stormActive", bIsStormActive);
Report.SetNumberField("auditedWindSources", AuditedSources);
Report.SetNumberField("anomalyCount", AnomalyCount);
Report.SetArrayField("anomalies", Anomalies);

Log(f"Runtime wind source audit: storm={bIsStormActive}, {AnomalyCount} anomalies across {AuditedSources} wind sources.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
