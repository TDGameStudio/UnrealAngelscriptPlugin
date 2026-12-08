/**
 * @version v1
 * @summary Duplicates selected actors around a central pivot marker with radial rotational symmetry for circular arenas.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * duplicate-selected-around-radial-symmetry
 */
/**
 * @begin duplicate-selected-around-radial-symmetry
 * @summary Clones the current selection five additional times around a RadialPivot actor, rotating both offset vector and actor yaw by 60-degree increments.
 * @topic CodeMode
 */

TArray<AActor> PivotMarkers;
GetAllActorsOfClassWithTag(FName("RadialPivot"), PivotMarkers);
FVector PivotCenter = (PivotMarkers.Num() > 0 && PivotMarkers[0] != nullptr) ? PivotMarkers[0].GetActorLocation() : FVector::ZeroVector;

TArray<AActor> SourceActors = CodeMode::Editor::GetSelectedActors();
int32 SymmetryFolds = 6;
float64 StepAngleDeg = 360.0 / float64(SymmetryFolds);
int32 TotalSpawned = 0;

if (SourceActors.Num() == 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Select one or more actors to duplicate around the radial symmetry pivot.");
}
else
{
	for (int32 Fold = 1; Fold < SymmetryFolds; ++Fold)
	{
		float64 AngleDeg = StepAngleDeg * float64(Fold);
		FQuat RotationQuat = FRotator(0.0, AngleDeg, 0.0).Quaternion();

		for (int32 Index = 0; Index < SourceActors.Num(); ++Index)
		{
			AActor Source = SourceActors[Index];
			if (Source == nullptr)
			{
				continue;
			}

			FVector RelPos = Source.GetActorLocation() - PivotCenter;
			FVector RotatedPos = PivotCenter + RotationQuat.RotateVector(RelPos);
			FRotator NewRot = (RotationQuat * Source.GetActorRotation().Quaternion()).Rotator();

			AActor Copy = SpawnActor(Source.GetClass(), RotatedPos, NewRot);
			if (Copy == nullptr)
			{
				continue;
			}

			Copy.Modify();
			Copy.SetActorScale3D(Source.GetActorScale3D());
			TotalSpawned += 1;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("symmetryFolds", SymmetryFolds);
Report.SetNumberField("sourceCount", SourceActors.Num());
Report.SetNumberField("totalSpawned", TotalSpawned);

UE_LOGFMT(LogAngelscript, Log, "Generated {}-fold radial symmetry layout with {} duplicated actors.", SymmetryFolds, TotalSpawned);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
