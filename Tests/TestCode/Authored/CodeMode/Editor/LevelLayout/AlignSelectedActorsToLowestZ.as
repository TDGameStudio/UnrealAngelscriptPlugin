/**
 * @version v1
 * @summary Aligns the bounding-box bottom of all selected level actors to match the lowest actor's floor plane.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * align-selected-actors-to-lowest-z
 */
/**
 * @begin align-selected-actors-to-lowest-z
 * @summary Computes each selected actor's world bounds bottom Z, determines the minimum elevation, and shifts higher actors downward cleanly.
 * @topic CodeMode
 */

TArray<AActor> Selected = CodeMode::Editor::GetSelectedActors();
FJsonObject Report;

if (Selected.Num() < 2)
{
	UE_LOGFMT(LogAngelscript, Warning, "At least two selected actors are required to align to the lowest Z plane.");
	Report.SetNumberField("selectedCount", Selected.Num());
	Report.SetNumberField("adjustedCount", 0);
	CodeMode::SetResultJson(Report.SaveToString(false));
}
else
{
	TArray<float64> BottomElevations;
	float64 LowestBottomZ = 100000000.0;

	for (int32 Index = 0; Index < Selected.Num(); ++Index)
	{
		AActor Actor = Selected[Index];
		if (Actor == nullptr)
		{
			BottomElevations.Add(0.0);
			continue;
		}

		FVector Origin;
		FVector Extent;
		Actor.GetActorBounds(false, Origin, Extent);
		float64 BottomZ = Origin.Z - Extent.Z;
		BottomElevations.Add(BottomZ);
		if (BottomZ < LowestBottomZ)
		{
			LowestBottomZ = BottomZ;
		}
	}

	int32 AdjustedCount = 0;
	FJsonArray AdjustedEntries;

	for (int32 Index = 0; Index < Selected.Num(); ++Index)
	{
		AActor Actor = Selected[Index];
		if (Actor == nullptr)
		{
			continue;
		}

		float64 DeltaZ = BottomElevations[Index] - LowestBottomZ;
		if (FMath::Abs(DeltaZ) <= 0.05)
		{
			continue;
		}

		FVector Loc = Actor.GetActorLocation();
		Actor.Modify();
		{ USceneComponent _Root = Actor.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(FVector(Loc.X, Loc.Y, Loc.Z - DeltaZ), false, _Sweep, true); } }
		AdjustedCount += 1;

		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetNumberField("shiftDownCm", DeltaZ);
		AdjustedEntries.AddObject(Item);
	}

	Report.SetNumberField("lowestFloorZ", LowestBottomZ);
	Report.SetNumberField("adjustedCount", AdjustedCount);
	Report.SetArrayField("adjustedActors", AdjustedEntries);

	UE_LOGFMT(LogAngelscript, Log, "Aligned {} selected actors to lowest floor plane Z={}.", AdjustedCount, LowestBottomZ);
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
