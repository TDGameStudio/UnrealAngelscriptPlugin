/**
 * @version v1
 * @summary Validates a FullSource actor transform mutation script under bCompileOnly dry-run mode without executing side effects.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:DryRunValidation
 *
 * validate-dry-run-compile-only-mutation-guard
 */
/**
 * @begin validate-dry-run-compile-only-mutation-guard
 * @summary Type-checks world actor snapping and JSON reporting logic in FullSource mode so bCompileOnly verifies symbols with zero mutation.
 * @topic CodeMode
 */
FVector SnapLocationToGrid(FVector InputLocation, float64 GridSize)
{
	float64 SafeGrid = GridSize > 0.0 ? GridSize : 10.0;
	return FVector(
		FMath::RoundToDouble(InputLocation.X / SafeGrid) * SafeGrid,
		FMath::RoundToDouble(InputLocation.Y / SafeGrid) * SafeGrid,
		FMath::RoundToDouble(InputLocation.Z / SafeGrid) * SafeGrid
	);
}

void Main()
{
	UWorld World = GetCurrentWorld();
	TArray<AActor> SceneActors;
	GetAllActorsOfClass(SceneActors);

	int32 CandidateCount = 0;
	for (AActor Actor : SceneActors)
	{
		if (Actor == nullptr || Actor.IsHidden())
		{
			continue;
		}
		FVector CurrentLoc = Actor.GetActorLocation();
		FVector SnappedLoc = SnapLocationToGrid(CurrentLoc, 10.0);
		if (!CurrentLoc.Equals(SnappedLoc, 0.01))
		{
			CandidateCount += 1;
		}
	}

	FJsonObject Report;
	Report.SetStringField("world", World != nullptr ? World.GetName().ToString() : "None");
	Report.SetNumberField("scannedActors", SceneActors.Num());
	Report.SetNumberField("unsnappedCandidates", CandidateCount);
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
