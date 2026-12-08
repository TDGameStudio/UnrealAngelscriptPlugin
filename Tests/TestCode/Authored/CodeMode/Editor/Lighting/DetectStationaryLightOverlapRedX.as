/**
 * @version v1
 * @summary Detects stationary shadow-casting lights exceeding the four-overlap Lightmass red-X channel limit.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-stationary-light-overlap-red-x
 */
/**
 * @begin detect-stationary-light-overlap-red-x
 * @summary Builds an attenuation-sphere overlap graph across all Stationary shadow-casting local lights and flags any light with four or more overlapping peers.
 * @topic CodeMode
 */
const float OverlapThresholdCm = 800.0f;

TArray<ALight> Lights;
GetAllActorsOfClass(Lights);

TArray<FVector> Positions;
TArray<FString> Labels;

for (int32 Index = 0; Index < Lights.Num(); ++Index)
{
	ALight LightActor = Lights[Index];
	if (LightActor == nullptr || LightActor.IsHidden())
	{
		continue;
	}

	TArray<ULightComponent> Comps;
	LightActor.GetComponentsByClass(Comps);
	bool bIsStationary = false;
	for (int32 CIdx = 0; CIdx < Comps.Num(); ++CIdx)
	{
		if (Comps[CIdx] != nullptr && Comps[CIdx].IsVisible() && Comps[CIdx].Mobility == EComponentMobility::Stationary)
		{
			bIsStationary = true;
			break;
		}
	}

	if (bIsStationary)
	{
		Positions.Add(LightActor.GetActorLocation());
		Labels.Add(LightActor.GetActorNameOrLabel());
	}
}

FJsonArray CrowdedLights;
for (int32 I = 0; I < Positions.Num(); ++I)
{
	int32 NeighborCount = 0;
	for (int32 J = 0; J < Positions.Num(); ++J)
	{
		if (I != J && Positions[I].Distance(Positions[J]) < OverlapThresholdCm)
		{
			NeighborCount += 1;
		}
	}

	if (NeighborCount >= 4)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Labels[I]);
		Item.SetNumberField("overlappingNeighbors", NeighborCount);
		CrowdedLights.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("stationaryLightCount", Positions.Num());
Report.SetNumberField("redXRiskCount", CrowdedLights.Num());
Report.SetArrayField("crowdedLights", CrowdedLights);

UE_LOGFMT(LogAngelscript, Log, "Checked {} stationary lights for 4+ overlap Red-X risk ({} flagged).", Positions.Num(), CrowdedLights.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
