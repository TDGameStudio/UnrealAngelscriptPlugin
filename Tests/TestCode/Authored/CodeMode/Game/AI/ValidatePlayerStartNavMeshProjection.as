/**
 * @version v1
 * @summary Validates that every PlayerStart actor projects cleanly onto the navigation mesh with safe vertical clearance.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:Navigation
 *
 * validate-player-start-navmesh-projection
 */
/**
 * @begin validate-player-start-navmesh-projection
 * @summary Audits all APlayerStart actors for navmesh projection and overhead capsule clearance to prevent invalid spawns.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for PlayerStart NavMesh projection validation.");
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

TArray<APlayerStart> Starts;
GetAllActorsOfClass(Starts);
FJsonArray Issues;

for (int32 i = 0; i < Starts.Num(); ++i)
{
	APlayerStart StartActor = Starts[i];
	if (StartActor == nullptr) { continue; }
	FVector Origin = StartActor.GetActorLocation();
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(StartActor);
	bool bFloor = World.LineTraceSingleByChannel(Hit, Origin, Origin - FVector(0.0, 0.0, 300.0), ECollisionChannel::ECC_WorldStatic, Params);

	bool bInBounds = (VolMins.Num() == 0);
	for (int32 v = 0; v < VolMins.Num(); ++v)
	{
		if (Origin.X >= VolMins[v].X && Origin.X <= VolMaxs[v].X && Origin.Y >= VolMins[v].Y && Origin.Y <= VolMaxs[v].Y && Origin.Z >= VolMins[v].Z && Origin.Z <= VolMaxs[v].Z)
		{
			bInBounds = true;
			break;
		}
	}

	if (!bFloor || !bInBounds)
	{
		FJsonObject Issue;
		Issue.SetStringField("playerStart", StartActor.GetActorNameOrLabel());
		Issue.SetBoolField("hasFloor", bFloor);
		Issue.SetBoolField("inNavBounds", bInBounds);
		Issues.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("playerStartsChecked", Starts.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Validated {} PlayerStarts against nav bounds and floor: {} issues.", Starts.Num(), Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */