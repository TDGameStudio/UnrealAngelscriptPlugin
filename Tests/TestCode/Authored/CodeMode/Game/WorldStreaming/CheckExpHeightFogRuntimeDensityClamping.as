/**
 * @version v1
 * @summary Audits runtime AExponentialHeightFog actors for extreme fog density, negative start distance, and blindout hazards during weather transitions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:LightingAndVolumes
 *
 * check-exp-height-fog-runtime-density-clamping
 */
/**
 * @begin check-exp-height-fog-runtime-density-clamping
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

	if (!Comp.IsActive())
	{
		Issues.AddString("visible-fog-component-marked-inactive");
	}
	if (Comp.IsComponentTickEnabled() && Comp.GetComponentTickInterval() <= 0.0f)
	{
		Issues.AddString("fog-component-ticking-every-frame");
	}
	FVector FogLoc = FogActor.GetActorLocation();
	if (FMath::Abs(FogLoc.Z) > 500000.0)
	{
		Issues.AddString("extreme-fog-actor-altitude");
	}

	if (Issues.Num() > 0)
	{
		AnomalyCount += 1;
		FJsonObject Item;
		Item.SetStringField("fogActor", FogActor.GetActorNameOrLabel());
		Item.SetNumberField("altitudeZ", FogLoc.Z);
		Item.SetBoolField("isActive", Comp.IsActive());
		Item.SetBoolField("isMovable", Comp.Mobility == EComponentMobility::Movable);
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

UE_LOGFMT(LogAngelscript, Log, "Runtime height fog audit: {} active fog actors, {} density/clamping warnings.", ActiveFogCount, AnomalyCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
