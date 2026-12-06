/**
 * @version v1
 * @summary Runs navigation raycasts between sequential patrol waypoints to detect thin navmesh gaps or unwalkable seams.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:Navigation
 *
 * validate-navigation-raycast-line-of-sight
 */
/**
 * @begin validate-navigation-raycast-line-of-sight
 * @summary Executes UNavigationSystemV1::NavigationRaycast between consecutive NavCorridor-tagged markers to catch broken walkways.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for navigation raycast validation.");
}

UNavigationSystemV1 NavSys = UNavigationSystemV1::GetCurrent(World);
if (NavSys == nullptr)
{
	Throw("UNavigationSystemV1 is unavailable in the current world.");
}

TArray<AActor> CorridorMarkers;
GetAllActorsOfClassWithTag(n"NavCorridor", CorridorMarkers);

FJsonArray BlockedSegments;
int32 ClearSegments = 0;

for (int32 Index = 0; Index + 1 < CorridorMarkers.Num(); ++Index)
{
	AActor StartMarker = CorridorMarkers[Index];
	AActor EndMarker = CorridorMarkers[Index + 1];
	if (StartMarker == nullptr || EndMarker == nullptr)
	{
		continue;
	}

	FVector StartPos = StartMarker.GetActorLocation();
	FVector EndPos = EndMarker.GetActorLocation();
	FVector HitLocation;
	bool bHitEdge = UNavigationSystemV1::NavigationRaycast(World, StartPos, EndPos, HitLocation, nullptr, nullptr);

	if (bHitEdge)
	{
		FJsonObject Seg;
		Seg.SetStringField("from", StartMarker.GetActorNameOrLabel());
		Seg.SetStringField("to", EndMarker.GetActorNameOrLabel());
		Seg.SetNumberField("hitX", HitLocation.X);
		Seg.SetNumberField("hitY", HitLocation.Y);
		Seg.SetNumberField("hitZ", HitLocation.Z);
		Seg.SetNumberField("distanceToHit", StartPos.Distance(HitLocation));
		BlockedSegments.AddObject(Seg);
		Warning(f"Navigation raycast hit navmesh edge between {StartMarker.GetActorNameOrLabel()} and {EndMarker.GetActorNameOrLabel()}.");
	}
	else
	{
		ClearSegments += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("markerCount", CorridorMarkers.Num());
Report.SetNumberField("clearSegments", ClearSegments);
Report.SetNumberField("blockedSegmentCount", BlockedSegments.Num());
Report.SetArrayField("blockedSegments", BlockedSegments);

Log(f"Navigation raycast audit: {ClearSegments} clear segments, {BlockedSegments.Num()} blocked edges.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
