/**
 * @version v1
 * @summary Samples random reachable navigation points around combat arenas to measure navigable density and spot trapped islands.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:Navigation
 *
 * sample-random-reachable-points-density
 */
/**
 * @begin sample-random-reachable-points-density
 * @summary Runs repeated GetRandomReachablePointInRadius probes around CombatZone anchors to quantify navigable area spread.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for reachable point density sampling.");
}

UNavigationSystemV1 NavSys = UNavigationSystemV1::GetCurrent(World);
if (NavSys == nullptr)
{
	Throw("UNavigationSystemV1 is unavailable in the active world.");
}

TArray<AActor> ZoneAnchors;
GetAllActorsOfClassWithTag(n"CombatZone", ZoneAnchors);

int32 SamplesPerZone = 16;
float32 SearchRadius = 1500.0f;
FJsonArray ZoneSummaries;
int32 LowDensityZones = 0;

for (int32 ZoneIdx = 0; ZoneIdx < ZoneAnchors.Num(); ++ZoneIdx)
{
	AActor Anchor = ZoneAnchors[ZoneIdx];
	if (Anchor == nullptr)
	{
		continue;
	}

	FVector Origin = Anchor.GetActorLocation();
	int32 SuccessCount = 0;
	float64 MaxObservedRadius = 0.0;

	for (int32 SampleIdx = 0; SampleIdx < SamplesPerZone; ++SampleIdx)
	{
		FVector RandomPoint;
		bool bFound = UNavigationSystemV1::GetRandomReachablePointInRadius(World, Origin, RandomPoint, SearchRadius, nullptr, nullptr);
		if (bFound)
		{
			SuccessCount += 1;
			float64 Dist = Origin.Distance(RandomPoint);
			if (Dist > MaxObservedRadius)
			{
				MaxObservedRadius = Dist;
			}
		}
	}

	float64 SuccessRate = float64(SuccessCount) / float64(SamplesPerZone);
	bool bTrapped = (SuccessRate < 0.75 || MaxObservedRadius < 250.0);
	if (bTrapped)
	{
		LowDensityZones += 1;
		Warning(f"CombatZone {Anchor.GetActorNameOrLabel()} has low navigable reach (rate={SuccessRate}, maxRadius={MaxObservedRadius}).");
	}

	FJsonObject Summary;
	Summary.SetStringField("zone", Anchor.GetActorNameOrLabel());
	Summary.SetNumberField("successCount", SuccessCount);
	Summary.SetNumberField("samples", SamplesPerZone);
	Summary.SetNumberField("maxObservedRadius", MaxObservedRadius);
	Summary.SetBoolField("flaggedLowDensity", bTrapped);
	ZoneSummaries.AddObject(Summary);
}

FJsonObject Report;
Report.SetNumberField("zonesSampled", ZoneAnchors.Num());
Report.SetNumberField("lowDensityZoneCount", LowDensityZones);
Report.SetArrayField("zones", ZoneSummaries);

Log(f"Navigable density audit: {LowDensityZones} low-density zones out of {ZoneAnchors.Num()} combat zones.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
