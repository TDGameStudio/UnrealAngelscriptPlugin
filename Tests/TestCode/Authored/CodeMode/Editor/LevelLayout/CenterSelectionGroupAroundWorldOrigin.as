/**
 * @version v1
 * @summary Translates an entire selected group of actors so their collective bounding centroid sits at the world origin.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * center-selection-group-around-world-origin
 */
/**
 * @begin center-selection-group-around-world-origin
 * @summary Calculates the average world position of all selected actors and shifts every member by the negated centroid while preserving relative layout.
 * @topic CodeMode
 */

TArray<AActor> Selected = CodeMode::Editor::GetSelectedActors();
FJsonObject Report;

if (Selected.Num() == 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "No actors selected to center around the world origin.");
	Report.SetNumberField("centeredCount", 0);
	CodeMode::SetResultJson(Report.SaveToString(false));
}
else
{
	FVector SumLocations = FVector::ZeroVector;
	int32 ValidCount = 0;

	for (int32 Index = 0; Index < Selected.Num(); ++Index)
	{
		if (Selected[Index] != nullptr)
		{
			SumLocations += Selected[Index].GetActorLocation();
			ValidCount += 1;
		}
	}

	FVector Centroid = ValidCount > 0 ? (SumLocations / float64(ValidCount)) : FVector::ZeroVector;
	int32 MovedCount = 0;

	for (int32 Index = 0; Index < Selected.Num(); ++Index)
	{
		AActor Actor = Selected[Index];
		if (Actor == nullptr)
		{
			continue;
		}

		FVector CenteredPos = Actor.GetActorLocation() - Centroid;
		Actor.Modify();
		{ USceneComponent _Root = Actor.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(CenteredPos, false, _Sweep, true); } }
		MovedCount += 1;
	}

	Report.SetNumberField("centeredCount", MovedCount);
	Report.SetNumberField("shiftX", -Centroid.X);
	Report.SetNumberField("shiftY", -Centroid.Y);
	Report.SetNumberField("shiftZ", -Centroid.Z);

	UE_LOGFMT(LogAngelscript, Log, "Centered {} selected actors around world origin (applied offset {}, {}, {}).", MovedCount, -Centroid.X, -Centroid.Y, -Centroid.Z);
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
