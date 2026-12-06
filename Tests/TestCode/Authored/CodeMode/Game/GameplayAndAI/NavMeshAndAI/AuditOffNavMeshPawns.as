/**
 * @version v1
 * @summary Projects every runtime pawn onto the active navigation mesh and flags stranded or vertically drifted pawns.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:Navigation
 *
 * audit-off-navmesh-pawns
 */
/**
 * @begin audit-off-navmesh-pawns
 * @summary Projects all APawn actors onto UNavigationSystemV1 to detect pawns off the navmesh or exceeding vertical drift tolerances.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for off-navmesh pawn audit.");
}

UNavigationSystemV1 NavSys = UNavigationSystemV1::GetCurrent(World);
if (NavSys == nullptr)
{
	Throw("UNavigationSystemV1 is unavailable in the current world.");
}

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

FVector QueryExtent(120.0, 120.0, 250.0);
float64 MaxAllowedZDrift = 80.0;

FJsonArray OffNavMeshList;
FJsonArray DriftedList;
int32 ProjectedCount = 0;

for (int32 Index = 0; Index < Pawns.Num(); ++Index)
{
	APawn Pawn = Pawns[Index];
	if (Pawn == nullptr || Pawn.IsHidden())
	{
		continue;
	}

	FVector PawnLoc = Pawn.GetActorLocation();
	FVector ProjectedLoc;
	bool bOnNavMesh = NavSys.ProjectPointToNavigation(PawnLoc, ProjectedLoc, nullptr, nullptr, QueryExtent);

	if (!bOnNavMesh)
	{
		FJsonObject Entry;
		Entry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Entry.SetStringField("class", Pawn.GetClass().GetName());
		Entry.SetNumberField("x", PawnLoc.X);
		Entry.SetNumberField("y", PawnLoc.Y);
		Entry.SetNumberField("z", PawnLoc.Z);
		OffNavMeshList.AddObject(Entry);
		Warning(f"Pawn {Pawn.GetActorNameOrLabel()} is off NavMesh at ({PawnLoc.X}, {PawnLoc.Y}, {PawnLoc.Z}).");
		continue;
	}

	ProjectedCount += 1;
	float64 VerticalDrift = Math::Abs(PawnLoc.Z - ProjectedLoc.Z);
	if (VerticalDrift > MaxAllowedZDrift)
	{
		FJsonObject DriftEntry;
		DriftEntry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		DriftEntry.SetNumberField("zDrift", VerticalDrift);
		DriftEntry.SetNumberField("pawnZ", PawnLoc.Z);
		DriftEntry.SetNumberField("navZ", ProjectedLoc.Z);
		DriftedList.AddObject(DriftEntry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalPawns", Pawns.Num());
Report.SetNumberField("projectedCount", ProjectedCount);
Report.SetNumberField("offNavMeshCount", OffNavMeshList.Num());
Report.SetNumberField("verticalDriftCount", DriftedList.Num());
Report.SetArrayField("offNavMeshPawns", OffNavMeshList);
Report.SetArrayField("driftedPawns", DriftedList);

Log(f"Off-NavMesh pawn audit: {OffNavMeshList.Num()} stranded and {DriftedList.Num()} vertically drifted out of {Pawns.Num()} pawns.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
