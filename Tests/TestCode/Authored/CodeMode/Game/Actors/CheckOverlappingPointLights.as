/**
 * @version v1
 * @summary Audits active point lights for excessive sphere-of-influence overlap that causes shadow-caster overdraw and stationary light invalidation.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-overlapping-point-lights
 */
/**
 * @begin check-overlapping-point-lights
 * @summary Computes pairwise attenuation sphere intersections among visible point lights and reports hotspot clusters exceeding the overlap budget.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for point light overlap check.");
}

const int32 MaxOverlapsPerLight = 4;
const float64 DefaultInfluenceRadius = 1000.0;
TArray<APointLight> PointLights;
GetAllActorsOfClass(PointLights);

TArray<APointLight> ActiveLights;
TArray<FVector> LightCenters;
TArray<float64> LightRadii;

for (int32 Idx = 0; Idx < PointLights.Num(); ++Idx)
{
	APointLight Light = PointLights[Idx];
	if (Light == nullptr || Light.IsHidden())
	{
		continue;
	}

	USceneComponent Root = Light.GetRootComponent();
	if (Root == nullptr || !Root.IsVisible())
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Light.GetActorBounds(false, Origin, Extent);
	float64 Radius = Extent.Size() > 1.0 ? Extent.Size() : DefaultInfluenceRadius;

	ActiveLights.Add(Light);
	LightCenters.Add(Root.GetWorldLocation());
	LightRadii.Add(Radius);
}

int32 HotspotCount = 0;
int32 MaxOverlapObserved = 0;
FJsonArray Hotspots;

for (int32 First = 0; First < ActiveLights.Num(); ++First)
{
	int32 OverlapCount = 0;
	FJsonArray Neighbors;

	for (int32 Second = 0; Second < ActiveLights.Num(); ++Second)
	{
		if (First == Second)
		{
			continue;
		}

		float64 Dist = LightCenters[First].Distance(LightCenters[Second]);
		if (Dist < (LightRadii[First] + LightRadii[Second]))
		{
			OverlapCount += 1;
			if (Neighbors.Num() < 12)
			{
				Neighbors.AddString(ActiveLights[Second].GetActorNameOrLabel());
			}
		}
	}

	if (OverlapCount > MaxOverlapObserved)
	{
		MaxOverlapObserved = OverlapCount;
	}

	if (OverlapCount > MaxOverlapsPerLight)
	{
		HotspotCount += 1;
		FJsonObject Hotspot;
		Hotspot.SetStringField("light", ActiveLights[First].GetActorNameOrLabel());
		Hotspot.SetNumberField("radius", LightRadii[First]);
		Hotspot.SetNumberField("overlapCount", OverlapCount);
		Hotspot.SetArrayField("overlappingNeighbors", Neighbors);
		Hotspots.AddObject(Hotspot);
	}
}

FJsonObject Report;
Report.SetNumberField("activePointLights", ActiveLights.Num());
Report.SetNumberField("overlapBudget", MaxOverlapsPerLight);
Report.SetNumberField("maxOverlapObserved", MaxOverlapObserved);
Report.SetNumberField("hotspotCount", HotspotCount);
Report.SetArrayField("hotspots", Hotspots);

UE_LOGFMT(LogAngelscript, Log, "Point light overlap check: {} lights exceed {} overlapping neighbors (max={}).", HotspotCount, MaxOverlapsPerLight, MaxOverlapObserved);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
