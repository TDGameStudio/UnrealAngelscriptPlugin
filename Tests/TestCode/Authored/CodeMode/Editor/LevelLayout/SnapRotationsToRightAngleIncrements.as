/**
 * @version v1
 * @summary Quantizes modular architectural wall actors to exact 90-degree rotational increments to close seam gaps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * snap-rotations-to-right-angle-increments
 */
/**
 * @begin snap-rotations-to-right-angle-increments
 * @summary Rounds pitch, yaw, and roll of ModularWall actors to the nearest 90-degree step and records total angular correction.
 * @topic CodeMode
 */
TArray<AActor> ModularWalls;
GetAllActorsOfClassWithTag(FName("ModularWall"), ModularWalls);

float64 SnapStepDeg = 90.0;
int32 QuantizedCount = 0;
float64 TotalCorrectionDeg = 0.0;
FJsonArray QuantizedList;

for (int32 Index = 0; Index < ModularWalls.Num(); ++Index)
{
	AActor Wall = ModularWalls[Index];
	if (Wall == nullptr)
	{
		continue;
	}

	FRotator CurrentRot = Wall.GetActorRotation();
	FRotator SnappedRot(
		FMath::RoundToFloat(CurrentRot.Pitch / SnapStepDeg) * SnapStepDeg,
		FMath::RoundToFloat(CurrentRot.Yaw / SnapStepDeg) * SnapStepDeg,
		FMath::RoundToFloat(CurrentRot.Roll / SnapStepDeg) * SnapStepDeg
	);

	float64 AngularError = FMath::Abs(CurrentRot.Pitch - SnappedRot.Pitch)
		+ FMath::Abs(CurrentRot.Yaw - SnappedRot.Yaw)
		+ FMath::Abs(CurrentRot.Roll - SnappedRot.Roll);

	if (AngularError <= 0.01)
	{
		continue;
	}

	Wall.Modify();
	{ USceneComponent _Root = Wall.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldRotation(SnappedRot, false, _Sweep, true); } }
	QuantizedCount += 1;
	TotalCorrectionDeg += AngularError;

	FJsonObject Entry;
	Entry.SetStringField("actor", Wall.GetActorNameOrLabel());
	Entry.SetNumberField("angularCorrectionDeg", AngularError);
	Entry.SetNumberField("snappedYawDeg", SnappedRot.Yaw);
	QuantizedList.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("wallCount", ModularWalls.Num());
Report.SetNumberField("quantizedCount", QuantizedCount);
Report.SetNumberField("totalCorrectionDeg", TotalCorrectionDeg);
Report.SetArrayField("quantizedWalls", QuantizedList);

UE_LOGFMT(LogAngelscript, Log, "Snapped {} modular walls to 90-degree increments (total correction {} deg).", QuantizedCount, TotalCorrectionDeg);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
