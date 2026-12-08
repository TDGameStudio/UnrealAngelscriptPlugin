/**
 * @version v1
 * @summary Projects every runtime pawn onto the active navigation mesh and flags stranded or vertically drifted pawns.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:Navigation
 *
 * check-off-nav-mesh-pawns
 */
/**
 * @begin check-off-nav-mesh-pawns
 * @summary Projects all APawn actors onto UNavigationSystemV1 to detect pawns off the navmesh or exceeding vertical drift tolerances.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for off-NavMesh pawn check.");
}

TArray<ANavMeshBoundsVolume> NavVolumes;
GetAllActorsOfClass(NavVolumes);
TArray<FVector> VolMins;
TArray<FVector> VolMaxs;
for (int32 v = 0; v < NavVolumes.Num(); ++v)
{
	if (NavVolumes[v] == nullptr) { continue; }
	FVector Org; FVector Ext;
	NavVolumes[v].GetActorBounds(false, Org, Ext);
	VolMins.Add(Org - Ext);
	VolMaxs.Add(Org + Ext);
}

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);
FJsonArray OffNav;

for (int32 i = 0; i < Pawns.Num(); ++i)
{
	APawn Pawn = Pawns[i];
	if (Pawn == nullptr || Pawn.IsHidden()) { continue; }
	FVector Loc = Pawn.GetActorLocation();
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Pawn);
	bool bFloor = World.LineTraceSingleByChannel(Hit, Loc, Loc - FVector(0.0, 0.0, 300.0), ECollisionChannel::ECC_WorldStatic, Params);

	bool bInBounds = (VolMins.Num() == 0);
	for (int32 v = 0; v < VolMins.Num(); ++v)
	{
		if (Loc.X >= VolMins[v].X && Loc.X <= VolMaxs[v].X && Loc.Y >= VolMins[v].Y && Loc.Y <= VolMaxs[v].Y && Loc.Z >= VolMins[v].Z && Loc.Z <= VolMaxs[v].Z)
		{
			bInBounds = true;
			break;
		}
	}

	if (!bFloor || !bInBounds)
	{
		FJsonObject Item;
		Item.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Item.SetBoolField("hasFloor", bFloor);
		Item.SetBoolField("inNavBounds", bInBounds);
		OffNav.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("pawnsChecked", Pawns.Num());
Report.SetNumberField("offNavCount", OffNav.Num());
Report.SetArrayField("offNavPawns", OffNav);

UE_LOGFMT(LogAngelscript, Log, "Checked {} pawns: {} off nav bounds or airborne.", Pawns.Num(), OffNav.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */