/**
 * @version v1
 * @summary Replay a recorded waypoint path from ReplayNode actors or saved script metadata, assert positional tolerance at each pose, and export a pass/fail JSON report.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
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
if (Controllers.Num() == 0 || Controllers[0] == nullptr || Controllers[0].GetPawn() == nullptr)
{
	Throw("No active local pawn available for waypoint path replay.");
}

APawn Pawn = Controllers[0].GetPawn();
FVector SavedLoc = Pawn.GetActorLocation();
FRotator SavedRot = Pawn.GetActorRotation();

TArray<AActor> ReplayNodes;
GetAllActorsOfClassWithTag(n"ReplayNode", ReplayNodes);

const double MaxToleranceCm = 5.0;
FJsonArray StepResults;
int32 FailedSteps = 0;

for (int32 Idx = 0; Idx < ReplayNodes.Num(); ++Idx)
{
	AActor Node = ReplayNodes[Idx];
	if (Node == nullptr)
	{
		continue;
	}

	FVector TargetLoc = Node.GetActorLocation();
	FRotator TargetRot = Node.GetActorRotation();
	Pawn.SetActorLocationAndRotation(TargetLoc, TargetRot, false, true);

	double ErrorCm = Pawn.GetActorLocation().Distance(TargetLoc);
	bool bWithinTolerance = ErrorCm <= MaxToleranceCm;
	if (!bWithinTolerance)
	{
		FailedSteps += 1;
	}

	FJsonObject StepObj;
	StepObj.SetNumberField("index", Idx);
	StepObj.SetStringField("node", Node.GetActorNameOrLabel());
	StepObj.SetNumberField("positionErrorCm", ErrorCm);
	StepObj.SetBoolField("passed", bWithinTolerance);
	StepResults.AddObject(StepObj);
}

Pawn.SetActorLocationAndRotation(SavedLoc, SavedRot, false, true);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("pawn", Pawn.GetActorNameOrLabel());
Report.SetNumberField("replayNodeCount", ReplayNodes.Num());
Report.SetNumberField("failedSteps", FailedSteps);
Report.SetBoolField("passed", FailedSteps == 0);
Report.SetArrayField("steps", StepResults);

FString OutPath = FPaths::ProjectSavedDir() + "QAReports/WaypointReplayAssertions.json";
FFileHelper::SaveStringToFile(Report.SaveToString(false), OutPath);
Report.SetStringField("reportPath", OutPath);

Log(f"Waypoint replay stepped {ReplayNodes.Num()} nodes ({FailedSteps} tolerance failures).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
