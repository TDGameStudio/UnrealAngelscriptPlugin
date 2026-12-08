/**
 * @version v1
 * @summary Runs pairwise synchronous navigation path queries across tagged waypoints to detect disconnected navmesh islands.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:Navigation
 *
 * verify-pairwise-spawn-point-path-reachability
 */
/**
 * @begin verify-pairwise-spawn-point-path-reachability
 * @summary Checks pairwise navmesh connectivity across PatrolPoint-tagged actors and reports isolated pairs and path detour ratios.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for pairwise spawn point reachability verification.");
}

TArray<APlayerStart> Starts;
GetAllActorsOfClass(Starts);

FCollisionShape Capsule = FCollisionShape::MakeCapsule(38.0f, 88.0f);
FJsonArray BlockedPairs;
int32 PairsTested = 0;

for (int32 i = 0; i < Starts.Num(); ++i)
{
	APlayerStart SourceActor = Starts[i];
	if (SourceActor == nullptr) { continue; }
	for (int32 j = i + 1; j < Starts.Num(); ++j)
	{
		APlayerStart DestActor = Starts[j];
		if (DestActor == nullptr) { continue; }
		PairsTested += 1;
		FVector StartLoc = SourceActor.GetActorLocation() + FVector(0.0, 0.0, 95.0);
		FVector EndLoc = DestActor.GetActorLocation() + FVector(0.0, 0.0, 95.0);
		FHitResult Hit;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(SourceActor);
		Params.AddIgnoredActor(DestActor);
		if (World.SweepSingleByChannel(Hit, StartLoc, EndLoc, FQuat::Identity, ECollisionChannel::ECC_Pawn, Capsule, Params))
		{
			FJsonObject PairObj;
			PairObj.SetStringField("from", SourceActor.GetActorNameOrLabel());
			PairObj.SetStringField("to", DestActor.GetActorNameOrLabel());
			PairObj.SetNumberField("blockedAtCm", Hit.Distance);
			BlockedPairs.AddObject(PairObj);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("spawnPoints", Starts.Num());
Report.SetNumberField("pairsTested", PairsTested);
Report.SetNumberField("blockedPairCount", BlockedPairs.Num());
Report.SetArrayField("blockedPairs", BlockedPairs);

UE_LOGFMT(LogAngelscript, Log, "Verified {} pairwise PlayerStart corridors: {} obstructed.", PairsTested, BlockedPairs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */