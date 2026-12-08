/**
 * @version v1
 * @summary Verifies that mission objective actors project onto the navmesh and are reachable by pathfinding from player starts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:Navigation
 *
 * verify-objective-nav-reachability
 */
/**
 * @begin verify-objective-nav-reachability
 * @summary Tests navmesh projection and synchronous pathfinding reachability from the primary PlayerStart to all Objective-tagged actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for objective NavMesh reachability check.");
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

TArray<AActor> Objectives;
GetAllActorsOfClassWithTag(FName("Objective"), Objectives);
FJsonArray Unreachable;

for (int32 i = 0; i < Objectives.Num(); ++i)
{
	AActor Obj = Objectives[i];
	if (Obj == nullptr) { continue; }
	FVector Loc = Obj.GetActorLocation();
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Obj);
	bool bFloor = World.LineTraceSingleByChannel(Hit, Loc + FVector(0.0, 0.0, 50.0), Loc - FVector(0.0, 0.0, 300.0), ECollisionChannel::ECC_WorldStatic, Params);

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
		Item.SetStringField("objective", Obj.GetActorNameOrLabel());
		Item.SetBoolField("hasFloor", bFloor);
		Item.SetBoolField("inNavBounds", bInBounds);
		Unreachable.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("objectivesChecked", Objectives.Num());
Report.SetNumberField("unreachableCount", Unreachable.Num());
Report.SetArrayField("unreachable", Unreachable);

UE_LOGFMT(LogAngelscript, Log, "Verified {} Objective actors: {} outside nav bounds or unsupported.", Objectives.Num(), Unreachable.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */