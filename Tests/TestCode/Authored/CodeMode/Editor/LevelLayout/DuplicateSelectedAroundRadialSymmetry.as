/**
 * @version v1
 * @summary Duplicates selected actors around a central pivot marker with radial rotational symmetry for circular arenas.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * duplicate-selected-around-radial-symmetry
 */
/**
 * @begin duplicate-selected-around-radial-symmetry
 * @summary Clones the current selection five additional times around a RadialPivot actor, rotating both offset vector and actor yaw by 60-degree increments.
 * @topic CodeMode
 */
UEditorActorSubsystem ActorSubsystem = UEditorActorSubsystem::Get();
if (ActorSubsystem == nullptr)
{
	Throw("UEditorActorSubsystem is unavailable.");
}

TArray<AActor> PivotMarkers;
GetAllActorsOfClassWithTag(n"RadialPivot", PivotMarkers);
FVector PivotCenter = (PivotMarkers.Num() > 0 && PivotMarkers[0] != nullptr) ? PivotMarkers[0].GetActorLocation() : FVector::ZeroVector;

TArray<AActor> SourceActors = ActorSubsystem.GetSelectedLevelActors();
int32 SymmetryFolds = 6;
float64 StepAngleDeg = 360.0 / float64(SymmetryFolds);
int32 TotalSpawned = 0;

if (SourceActors.Num() == 0)
{
	Warning("Select one or more actors to duplicate around the radial symmetry pivot.");
}
else
{
	for (int32 Fold = 1; Fold < SymmetryFolds; ++Fold)
	{
		float64 AngleDeg = StepAngleDeg * float64(Fold);
		FQuat RotationQuat = FRotator(0.0, AngleDeg, 0.0).Quaternion();
		TArray<AActor> Copies = ActorSubsystem.DuplicateActors(SourceActors);

		for (int32 Index = 0; Index < Copies.Num(); ++Index)
		{
			AActor Copy = Copies[Index];
			if (Copy == nullptr)
			{
				continue;
			}

			FVector RelPos = Copy.GetActorLocation() - PivotCenter;
			FVector RotatedPos = PivotCenter + RotationQuat.RotateVector(RelPos);
			FRotator NewRot = (RotationQuat * Copy.GetActorRotation().Quaternion()).Rotator();

			Copy.Modify();
			Copy.SetActorLocationAndRotation(RotatedPos, NewRot);
			TotalSpawned += 1;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("symmetryFolds", SymmetryFolds);
Report.SetNumberField("sourceCount", SourceActors.Num());
Report.SetNumberField("totalSpawned", TotalSpawned);

Log(f"Generated {SymmetryFolds}-fold radial symmetry layout with {TotalSpawned} duplicated actors.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
