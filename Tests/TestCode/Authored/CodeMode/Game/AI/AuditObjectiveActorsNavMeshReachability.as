/**
 * @version v1
 * @summary Verifies that mission objective actors project onto the navmesh and are reachable by pathfinding from player starts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:Navigation
 *
 * audit-objective-actors-navmesh-reachability
 */
/**
 * @begin audit-objective-actors-navmesh-reachability
 * @summary Tests navmesh projection and synchronous pathfinding reachability from the primary PlayerStart to all Objective-tagged actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for objective reachability audit.");
}

UNavigationSystemV1 NavSys = UNavigationSystemV1::GetCurrent(World);
if (NavSys == nullptr)
{
	Throw("UNavigationSystemV1 is missing in the active world.");
}

TArray<APlayerStart> Starts;
GetAllActorsOfClass(Starts);
if (Starts.Num() == 0 || Starts[0] == nullptr)
{
	Throw("At least one APlayerStart is required as the pathfinding origin.");
}

FVector StartOrigin = Starts[0].GetActorLocation();
TArray<AActor> Objectives;
GetAllActorsOfClassWithTag(n"Objective", Objectives);

FJsonArray UnreachableObjectives;
int32 ReachableCount = 0;

for (int32 Index = 0; Index < Objectives.Num(); ++Index)
{
	AActor Objective = Objectives[Index];
	if (Objective == nullptr)
	{
		continue;
	}

	FVector ObjLoc = Objective.GetActorLocation();
	FVector ProjectedObj;
	bool bOnNav = NavSys.ProjectPointToNavigation(ObjLoc, ProjectedObj, nullptr, nullptr, FVector(150.0, 150.0, 200.0));

	UNavigationPath NavPath = nullptr;
	if (bOnNav)
	{
		NavPath = NavSys.FindPathToLocationSynchronously(World, StartOrigin, ProjectedObj, nullptr, nullptr);
	}

	bool bValidCompletePath = (NavPath != nullptr && NavPath.IsValid() && !NavPath.IsPartial());
	if (!bValidCompletePath)
	{
		FJsonObject Failure;
		Failure.SetStringField("objective", Objective.GetActorNameOrLabel());
		Failure.SetBoolField("projectedOnNavMesh", bOnNav);
		Failure.SetBoolField("isPartial", NavPath != nullptr && NavPath.IsPartial());
		Failure.SetNumberField("straightDistance", StartOrigin.Distance(ObjLoc));
		UnreachableObjectives.AddObject(Failure);
		Warning(f"Objective {Objective.GetActorNameOrLabel()} is unreachable from PlayerStart {Starts[0].GetActorNameOrLabel()}.");
	}
	else
	{
		ReachableCount += 1;
	}
}

FJsonObject Report;
Report.SetStringField("originPlayerStart", Starts[0].GetActorNameOrLabel());
Report.SetNumberField("totalObjectives", Objectives.Num());
Report.SetNumberField("reachableCount", ReachableCount);
Report.SetNumberField("unreachableCount", UnreachableObjectives.Num());
Report.SetArrayField("unreachableObjectives", UnreachableObjectives);

Log(f"Objective reachability audit: {ReachableCount}/{Objectives.Num()} reachable from {Starts[0].GetActorNameOrLabel()}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
