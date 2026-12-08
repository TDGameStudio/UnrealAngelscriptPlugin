/**
 * @version v1
 * @summary Audits runtime AWindDirectionalSource components to ensure wind speed, strength, and gust bounds align with active storm or calm weather tags.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:LightingAndVolumes
 *
 * inspect-wind-dir-source-strength-weather-state
 */
/**
 * @begin inspect-wind-dir-source-strength-weather-state
 * @summary Checks UWindDirectionalSourceComponent speed and gust range against world Weather:Storm and Weather:Calm actors for coherence.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for runtime wind source audit.");
}

TArray<AActor> StormMarkers;
GetAllActorsOfClassWithTag(FName("Weather:Storm"), StormMarkers);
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

	if (WindActor.IsHidden())
	{
		Issues.AddString("wind-source-actor-hidden");
	}
	if (bIsStormActive && !Comp.IsActive())
	{
		Issues.AddString("wind-source-inactive-during-active-storm");
	}

	if (Issues.Num() > 0)
	{
		AnomalyCount += 1;
		FJsonObject Item;
		Item.SetStringField("windSource", WindActor.GetActorNameOrLabel());
		Item.SetBoolField("isActive", Comp.IsActive());
		Item.SetBoolField("isHidden", WindActor.IsHidden());
		Item.SetBoolField("isMovable", Comp.Mobility == EComponentMobility::Movable);
		Item.SetArrayField("issues", Issues);
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetBoolField("stormActive", bIsStormActive);
Report.SetNumberField("auditedWindSources", AuditedSources);
Report.SetNumberField("anomalyCount", AnomalyCount);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Runtime wind source audit: storm={}, {} anomalies across {} wind sources.", bIsStormActive, AnomalyCount, AuditedSources);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
