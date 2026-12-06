/**
 * @version v1
 * @summary Validate that all PlaytestPOI waypoints project onto the navigation mesh and remain reachable along consecutive patrol legs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:NavigationQA
 *
 * verify-navigable-poi-connectivity-matrix
 */
/**
 * @begin verify-navigable-poi-connectivity-matrix
 * @summary Projects PlaytestPOI locations onto the active NavMesh and verifies consecutive path connectivity to detect broken patrol routes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for POI NavMesh connectivity verification.");
}

UNavigationSystemV1 NavSys = UNavigationSystemV1::GetNavigationSystem();
if (NavSys == nullptr)
{
	Throw("No UNavigationSystemV1 instance available in the current world.");
}

TArray<AActor> Pois;
GetAllActorsOfClassWithTag(n"PlaytestPOI", Pois);

TArray<FVector> ProjectedPoints;
TArray<FString> ProjectedNames;
FJsonArray ProjectionFailures;
FJsonArray BrokenLegs;

FVector QueryExtent(150.0, 150.0, 250.0);

for (int32 Idx = 0; Idx < Pois.Num(); ++Idx)
{
	AActor Poi = Pois[Idx];
	if (Poi == nullptr)
	{
		continue;
	}

	FVector ProjectedLoc;
	bool bOnNav = UNavigationSystemV1::ProjectPointToNavigation(Poi.GetActorLocation(), ProjectedLoc, nullptr, nullptr, QueryExtent);
	if (bOnNav)
	{
		ProjectedPoints.Add(ProjectedLoc);
		ProjectedNames.Add(Poi.GetActorNameOrLabel());
	}
	else
	{
		FJsonObject Fail;
		Fail.SetStringField("poi", Poi.GetActorNameOrLabel());
		Fail.SetStringField("reason", "FailedNavMeshProjection");
		ProjectionFailures.AddObject(Fail);
	}
}

int32 ConnectedLegs = 0;
for (int32 Idx = 0; Idx + 1 < ProjectedPoints.Num(); ++Idx)
{
	FVector Start = ProjectedPoints[Idx];
	FVector End = ProjectedPoints[Idx + 1];
	UNavigationPath Path = UNavigationSystemV1::FindPathToLocationSynchronously(Start, End);
	bool bValid = Path != nullptr && Path.IsValid() && !Path.IsPartial();
	if (bValid)
	{
		ConnectedLegs += 1;
	}
	else
	{
		FJsonObject Leg;
		Leg.SetStringField("from", ProjectedNames[Idx]);
		Leg.SetStringField("to", ProjectedNames[Idx + 1]);
		Leg.SetBoolField("partial", Path != nullptr && Path.IsPartial());
		BrokenLegs.AddObject(Leg);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("poiCount", Pois.Num());
Report.SetNumberField("projectedCount", ProjectedPoints.Num());
Report.SetNumberField("connectedLegs", ConnectedLegs);
Report.SetNumberField("brokenLegCount", BrokenLegs.Num());
Report.SetArrayField("projectionFailures", ProjectionFailures);
Report.SetArrayField("brokenLegs", BrokenLegs);

Log(f"POI NavMesh connectivity verified {ConnectedLegs} connected legs and found {BrokenLegs.Num()} broken legs.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
