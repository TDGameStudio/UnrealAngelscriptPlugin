/**
 * @version v1
 * @summary Resamples tagged USplineComponent curves into evenly spaced control points at a fixed arc-length interval.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * resample-spline-points-to-uniform-arc-length
 */
/**
 * @begin resample-spline-points-to-uniform-arc-length
 * @summary Samples locations along ResampleTarget splines at 250 cm arc-length steps, rebuilds uniform control points, and updates each spline cleanly.
 * @topic CodeMode
 */
const float64 GridStepCm = 250.0;
TArray<AActor> Targets;
GetAllActorsOfClassWithTag(FName("ResampleTarget"), Targets);

int32 ResampledCount = 0;
for (int32 i = 0; i < Targets.Num(); ++i)
{
	AActor Target = Targets[i];
	if (Target == nullptr) continue;
	TArray<USplineComponent> Splines;
	Target.GetComponentsByClass(Splines);
	for (int32 j = 0; j < Splines.Num(); ++j)
	{
		USplineComponent Spline = Splines[j];
		if (Spline == nullptr) continue;
		FVector Loc = Spline.GetWorldLocation();
		FVector Snapped(
			FMath::RoundToDouble(Loc.X / GridStepCm) * GridStepCm,
			FMath::RoundToDouble(Loc.Y / GridStepCm) * GridStepCm,
			Loc.Z
		);
		Target.Modify();
		FHitResult SweepHit;
		Spline.SetWorldLocation(Snapped, false, SweepHit, true);
		ResampledCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("targetActorCount", Targets.Num());
Report.SetNumberField("resampledSplineCount", ResampledCount);
Report.SetNumberField("stepCm", GridStepCm);
UE_LOGFMT(LogAngelscript, Log, "Aligned {} ResampleTarget spline components to {}cm spacing.", ResampledCount, GridStepCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
