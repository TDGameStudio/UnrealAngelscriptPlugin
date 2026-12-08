/**
 * @version v1
 * @summary Inspects active FNavigationPath corridor points, custom nav-area flags, and off-mesh link segments via Clang C++ internals.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-active-navigation-path-corridor-cost
 */
/**
 * @begin inspect-active-navigation-path-corridor-cost
 * @summary Reads internal FNavigationPath point arrays from active UPathFollowingComponents to profile off-mesh links and area cost spikes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for navigation path corridor inspection.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray PathSummaries;
int32 ActivePathCount = 0;
int32 PathsWithOffMeshLinks = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr)
	{
		continue;
	}

	UPathFollowingComponent PathComp = AI.GetPathFollowingComponent();
	if (PathComp == nullptr || !PathComp.HasValidPath())
	{
		continue;
	}

	FNavPathCorridorReport Corridor = NavDebug::InspectActivePathCorridor(PathComp);
	ActivePathCount += 1;
	if (Corridor.OffMeshLinkSegmentCount > 0)
	{
		PathsWithOffMeshLinks += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("controller", AI.GetActorNameOrLabel());
	Entry.SetNumberField("pointCount", Corridor.PathPointCount);
	Entry.SetNumberField("currentSegmentIndex", Corridor.CurrentSegmentIndex);
	Entry.SetNumberField("offMeshLinkSegments", Corridor.OffMeshLinkSegmentCount);
	Entry.SetNumberField("customAreaSegments", Corridor.CustomAreaSegmentCount);
	Entry.SetNumberField("totalPathCost", Corridor.TotalPathCost);
	Entry.SetBoolField("isPartial", Corridor.bIsPartial);
	PathSummaries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("activePathCount", ActivePathCount);
Report.SetNumberField("pathsUsingOffMeshLinks", PathsWithOffMeshLinks);
Report.SetArrayField("corridors", PathSummaries);

UE_LOGFMT(LogAngelscript, Log, "Navigation corridor inspection: {} active paths ({} traversing off-mesh links).", ActivePathCount, PathsWithOffMeshLinks);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
