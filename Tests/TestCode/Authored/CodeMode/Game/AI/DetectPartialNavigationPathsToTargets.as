/**
 * @version v1
 * @summary Detects AI agents whose navigation paths to their active focus actors are partial or exhibit extreme detour ratios.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:Navigation
 *
 * detect-partial-navigation-paths-to-targets
 */
/**
 * @begin detect-partial-navigation-paths-to-targets
 * @summary Evaluates synchronous paths from each AI pawn to its controller focus actor to flag partial paths and blocked bottlenecks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for partial path detection.");
}

UNavigationSystemV1 NavSys = UNavigationSystemV1::GetCurrent(World);
if (NavSys == nullptr)
{
	Throw("UNavigationSystemV1 is unavailable in the active world.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

float64 HighDetourThreshold = 3.5;
FJsonArray PartialPaths;
FJsonArray ExtremeDetours;
int32 EvaluatedCount = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr)
	{
		continue;
	}

	APawn Pawn = AI.GetPawn();
	AActor FocusActor = AI.GetFocusActor();
	if (Pawn == nullptr || FocusActor == nullptr)
	{
		continue;
	}

	EvaluatedCount += 1;
	FVector PawnLoc = Pawn.GetActorLocation();
	FVector TargetLoc = FocusActor.GetActorLocation();
	UNavigationPath Path = NavSys.FindPathToLocationSynchronously(World, PawnLoc, TargetLoc, Pawn, nullptr);

	if (Path == nullptr || !Path.IsValid() || Path.IsPartial())
	{
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Entry.SetStringField("target", FocusActor.GetActorNameOrLabel());
		Entry.SetBoolField("isValid", Path != nullptr && Path.IsValid());
		Entry.SetBoolField("isPartial", Path != nullptr && Path.IsPartial());
		Entry.SetNumberField("pathCost", Path != nullptr ? Path.GetPathCost() : -1.0);
		PartialPaths.AddObject(Entry);
		continue;
	}

	float64 DirectDist = Math::Max(PawnLoc.Distance(TargetLoc), 1.0);
	float64 PathLen = Path.GetPathLength();
	float64 Ratio = PathLen / DirectDist;
	if (Ratio > HighDetourThreshold)
	{
		FJsonObject Detour;
		Detour.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Detour.SetStringField("target", FocusActor.GetActorNameOrLabel());
		Detour.SetNumberField("directDistance", DirectDist);
		Detour.SetNumberField("pathLength", PathLen);
		Detour.SetNumberField("detourRatio", Ratio);
		ExtremeDetours.AddObject(Detour);
	}
}

FJsonObject Report;
Report.SetNumberField("evaluatedAgents", EvaluatedCount);
Report.SetNumberField("partialPathCount", PartialPaths.Num());
Report.SetNumberField("extremeDetourCount", ExtremeDetours.Num());
Report.SetArrayField("partialPaths", PartialPaths);
Report.SetArrayField("extremeDetours", ExtremeDetours);

Log(f"Partial path audit: {PartialPaths.Num()} partial/invalid and {ExtremeDetours.Num()} high-detour paths across {EvaluatedCount} agents.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
