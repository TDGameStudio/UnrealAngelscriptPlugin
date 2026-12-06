/**
 * @version v1
 * @summary Detects overlapping attenuation spheres among local point and spot lights to catch stationary light overlap fallbacks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * detect-overlapping-point-light-radii
 */
/**
 * @begin detect-overlapping-point-light-radii
 * @summary Computes pairwise attenuation sphere intersections for active local lights and flags lights exceeding four overlaps.
 * @topic CodeMode
 */
const int32 StationaryOverlapLimit = 4;

TArray<ALight> LightActors;
GetAllActorsOfClass(LightActors);

TArray<ULocalLightComponent> ActiveLocals;
TArray<FString> LightLabels;
TArray<FVector> LightPositions;
TArray<float> LightRadii;

for (int32 Index = 0; Index < LightActors.Num(); ++Index)
{
	ALight Actor = LightActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<ULocalLightComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		ULocalLightComponent LocalComp = Comps[CompIdx];
		if (LocalComp == nullptr || !LocalComp.IsVisible() || LocalComp.Intensity <= 0.0)
		{
			continue;
		}

		ActiveLocals.Add(LocalComp);
		LightLabels.Add(Actor.GetActorNameOrLabel());
		LightPositions.Add(LocalComp.GetWorldLocation());
		LightRadii.Add(LocalComp.AttenuationRadius);
	}
}

int32 OverlapPairCount = 0;
int32 ExceedingLimitCount = 0;
FJsonArray HotspotLights;

for (int32 Left = 0; Left < ActiveLocals.Num(); ++Left)
{
	int32 OverlapsForLight = 0;
	for (int32 Right = 0; Right < ActiveLocals.Num(); ++Right)
	{
		if (Left == Right)
		{
			continue;
		}

		float Distance = LightPositions[Left].Distance(LightPositions[Right]);
		float CombinedRadius = LightRadii[Left] + LightRadii[Right];
		if (Distance < CombinedRadius)
		{
			OverlapsForLight += 1;
			if (Left < Right)
			{
				OverlapPairCount += 1;
			}
		}
	}

	if (OverlapsForLight >= StationaryOverlapLimit)
	{
		ExceedingLimitCount += 1;
		FJsonObject Item;
		Item.SetStringField("actor", LightLabels[Left]);
		Item.SetNumberField("attenuationRadius", LightRadii[Left]);
		Item.SetNumberField("overlapCount", OverlapsForLight);
		HotspotLights.AddObject(Item);
	}
}

if (ExceedingLimitCount > 0)
{
	Warning(f"Found {ExceedingLimitCount} local lights with >= {StationaryOverlapLimit} overlapping neighbors ({OverlapPairCount} total pairs).");
}
else
{
	Log(f"Checked {ActiveLocals.Num()} local lights; {OverlapPairCount} overlapping pairs found, none exceeding limit {StationaryOverlapLimit}.");
}

FJsonObject Report;
Report.SetNumberField("activeLocalLights", ActiveLocals.Num());
Report.SetNumberField("overlapPairCount", OverlapPairCount);
Report.SetNumberField("hotspotCount", ExceedingLimitCount);
Report.SetArrayField("hotspots", HotspotLights);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
