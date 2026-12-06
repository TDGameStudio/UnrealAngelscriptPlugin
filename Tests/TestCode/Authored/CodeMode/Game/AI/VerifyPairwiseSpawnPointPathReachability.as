/**
 * @version v1
 * @summary Runs pairwise synchronous navigation path queries across tagged waypoints to detect disconnected navmesh islands.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:Navigation
 *
 * verify-pairwise-spawn-point-path-reachability
 */
/**
 * @begin verify-pairwise-spawn-point-path-reachability
 * @summary Checks pairwise navmesh connectivity across PatrolPoint-tagged actors and reports isolated pairs and path detour ratios.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for pairwise waypoint connectivity check.");
}

UNavigationSystemV1 NavSys = UNavigationSystemV1::GetCurrent(World);
if (NavSys == nullptr)
{
	Throw("UNavigationSystemV1 is unavailable in the active world.");
}

TArray<AActor> Waypoints;
GetAllActorsOfClassWithTag(n"PatrolPoint", Waypoints);

int32 MaxSamples = Math::Min(Waypoints.Num(), 24);
FJsonArray DisconnectedPairs;
int32 TotalPairsChecked = 0;
int32 ConnectedPairs = 0;
float64 MaxDetourRatio = 0.0;

for (int32 SourceIdx = 0; SourceIdx < MaxSamples; ++SourceIdx)
{
	AActor SourceActor = Waypoints[SourceIdx];
	if (SourceActor == nullptr)
	{
		continue;
	}

	for (int32 DestIdx = SourceIdx + 1; DestIdx < MaxSamples; ++DestIdx)
	{
		AActor DestActor = Waypoints[DestIdx];
		if (DestActor == nullptr)
		{
			continue;
		}

		TotalPairsChecked += 1;
		FVector StartLoc = SourceActor.GetActorLocation();
		FVector EndLoc = DestActor.GetActorLocation();
		UNavigationPath Path = NavSys.FindPathToLocationSynchronously(World, StartLoc, EndLoc, nullptr, nullptr);

		if (Path == nullptr || !Path.IsValid() || Path.IsPartial())
		{
			FJsonObject PairObj;
			PairObj.SetStringField("from", SourceActor.GetActorNameOrLabel());
			PairObj.SetStringField("to", DestActor.GetActorNameOrLabel());
			PairObj.SetBoolField("partial", Path != nullptr && Path.IsPartial());
			DisconnectedPairs.AddObject(PairObj);
			continue;
		}

		ConnectedPairs += 1;
		float64 StraightDist = Math::Max(StartLoc.Distance(EndLoc), 1.0);
		float64 DetourRatio = Path.GetPathLength() / StraightDist;
		if (DetourRatio > MaxDetourRatio)
		{
			MaxDetourRatio = DetourRatio;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("waypointsSampled", MaxSamples);
Report.SetNumberField("pairsChecked", TotalPairsChecked);
Report.SetNumberField("connectedPairs", ConnectedPairs);
Report.SetNumberField("disconnectedPairCount", DisconnectedPairs.Num());
Report.SetNumberField("maxDetourRatio", MaxDetourRatio);
Report.SetArrayField("disconnectedPairs", DisconnectedPairs);

Log(f"Pairwise waypoint reachability: {ConnectedPairs}/{TotalPairsChecked} connected, {DisconnectedPairs.Num()} disconnected.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
