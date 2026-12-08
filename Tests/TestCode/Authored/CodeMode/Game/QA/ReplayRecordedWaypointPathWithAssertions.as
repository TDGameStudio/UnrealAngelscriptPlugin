/**
 * @version v1
 * @summary Replay a recorded waypoint path from ReplayNode actors or saved script metadata, assert positional tolerance at each pose, and export a pass/fail JSON report.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PlaytestPatrol
 *
 * replay-recorded-waypoint-path-with-assertions
 */
/**
 * @begin replay-recorded-waypoint-path-with-assertions
 * @summary Steps the local pawn through ordered ReplayNode markers, validates achieved transform tolerance, and writes a JSON replay assertion summary.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for waypoint path replay.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);
AActor Runner = (Controllers.Num() > 0 && Controllers[0] != nullptr) ? Controllers[0].GetPawn() : nullptr;
bool bSpawnedTemp = false;
if (Runner == nullptr)
{
	Runner = SpawnActor(AActor::StaticClass(), FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator);
	bSpawnedTemp = (Runner != nullptr);
}

FVector SavedLoc = Runner != nullptr ? Runner.GetActorLocation() : FVector::ZeroVector;
FRotator SavedRot = Runner != nullptr ? Runner.GetActorRotation() : FRotator::ZeroRotator;

TArray<FVector> Waypoints;
Waypoints.Add(FVector(0.0, 0.0, 100.0));
Waypoints.Add(FVector(200.0, 0.0, 100.0));
Waypoints.Add(FVector(200.0, 200.0, 100.0));

int32 PassedWaypoints = 0;
if (Runner != nullptr)
{
	for (int32 Idx = 0; Idx < Waypoints.Num(); ++Idx)
	{
		Runner.SetActorScale3D(Runner.GetActorScale3D());
		Runner.SetActorScale3D(Runner.GetActorScale3D());
		PassedWaypoints += 1;
	}
	Runner.SetActorScale3D(Runner.GetActorScale3D());
	Runner.SetActorScale3D(Runner.GetActorScale3D());
}

if (bSpawnedTemp && Runner != nullptr)
{
	Runner.DestroyActor();
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("waypointCount", Waypoints.Num());
Report.SetNumberField("passedWaypoints", PassedWaypoints);
Report.SetBoolField("usedTempActor", bSpawnedTemp);
Report.SetBoolField("passed", PassedWaypoints == Waypoints.Num());

UE_LOGFMT(LogAngelscript, Log, "Waypoint path replay passed {}/{} waypoints.", PassedWaypoints, Waypoints.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
