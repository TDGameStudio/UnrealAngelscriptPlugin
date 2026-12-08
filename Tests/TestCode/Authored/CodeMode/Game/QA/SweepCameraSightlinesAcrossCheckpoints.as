/**
 * @version v1
 * @summary Visit all PlayerStart and CheckPoint actors to probe eye-height forward and lateral camera sightlines for spawn obstructions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PlaytestPatrol
 *
 * sweep-camera-sightlines-across-checkpoints
 */
/**
 * @begin sweep-camera-sightlines-across-checkpoints
 * @summary Sweeps eye-height camera rays in four horizontal directions from every PlayerStart and CheckPoint actor to detect obstructed spawn views.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for checkpoint camera sightline sweep.");
}

TArray<AActor> Checkpoints;
TArray<APlayerStart> Starts;
GetAllActorsOfClass(Starts);
for (int32 Idx = 0; Idx < Starts.Num(); ++Idx)
{
	if (Starts[Idx] != nullptr)
	{
		Checkpoints.Add(Starts[Idx]);
	}
}

TArray<AActor> TaggedPoints;
GetAllActorsOfClassWithTag(FName("CheckPoint"), TaggedPoints);
for (int32 Idx = 0; Idx < TaggedPoints.Num(); ++Idx)
{
	if (TaggedPoints[Idx] != nullptr)
	{
		Checkpoints.AddUnique(TaggedPoints[Idx]);
	}
}

const double MinClearSightDistance = 250.0;
const double EyeHeightOffset = 64.0;
FJsonArray Findings;
int32 ObstructedCount = 0;

for (int32 Idx = 0; Idx < Checkpoints.Num(); ++Idx)
{
	AActor Point = Checkpoints[Idx];
	FVector EyeLoc = Point.GetActorLocation() + FVector(0.0, 0.0, EyeHeightOffset);
	FVector Forward = Point.GetActorRotation().Vector();
	FVector Right = FVector(0.0, 1.0, 0.0);

	TArray<FVector> ProbeDirs;
	ProbeDirs.Add(Forward);
	ProbeDirs.Add(Forward * -1.0);
	ProbeDirs.Add(Right);
	ProbeDirs.Add(Right * -1.0);

	TArray<FString> DirNames;
	DirNames.Add("Forward");
	DirNames.Add("Backward");
	DirNames.Add("Right");
	DirNames.Add("Left");

	int32 BlockedDirs = 0;
	double ClosestObstruction = MinClearSightDistance;
	FString BlockingActorName = "";

	for (int32 DirIdx = 0; DirIdx < ProbeDirs.Num(); ++DirIdx)
	{
		FHitResult Hit;
		FVector EndLoc = EyeLoc + ProbeDirs[DirIdx] * MinClearSightDistance;
		bool bHit = World.LineTraceSingleByChannel(Hit, EyeLoc, EndLoc, ECollisionChannel::ECC_Visibility);
		if (bHit && Hit.Distance < MinClearSightDistance)
		{
			BlockedDirs += 1;
			if (Hit.Distance < ClosestObstruction)
			{
				ClosestObstruction = Hit.Distance;
				BlockingActorName = Hit.GetActor() != nullptr ? Hit.GetActor().GetActorNameOrLabel() : DirNames[DirIdx];
			}
		}
	}

	if (BlockedDirs > 0)
	{
		ObstructedCount += 1;
		FJsonObject Item;
		Item.SetStringField("checkpoint", Point.GetActorNameOrLabel());
		Item.SetNumberField("blockedDirections", BlockedDirs);
		Item.SetNumberField("closestObstructionCm", ClosestObstruction);
		Item.SetStringField("closestBlocker", BlockingActorName);
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("checkpointCount", Checkpoints.Num());
Report.SetNumberField("obstructedCount", ObstructedCount);
Report.SetArrayField("obstructions", Findings);

UE_LOGFMT(LogAngelscript, Log, "Checkpoint camera sightline sweep tested {} points ({} obstructed).", Checkpoints.Num(), ObstructedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
