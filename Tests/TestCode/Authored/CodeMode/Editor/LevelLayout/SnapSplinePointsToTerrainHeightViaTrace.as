/**
 * @version v1
 * @summary Snaps tagged terrain-hugging spline control points vertically onto underlying ground geometry with a configurable clearance offset.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * snap-spline-points-to-terrain-height-via-trace
 */
/**
 * @begin snap-spline-points-to-terrain-height-via-trace
 * @summary Traces downward from each control point on TerrainHugSpline actors, updates point Z height with clearance offset, calls UpdateSpline, and logs max vertical shift.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available.");
}

const float64 ClearanceCm = 12.0;
TArray<AActor> Targets;
GetAllActorsOfClassWithTag(FName("TerrainHugSpline"), Targets);

int32 SnappedCount = 0;
float64 MaxShiftCm = 0.0;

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
		FHitResult GroundHit;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Target);
		if (World.LineTraceSingleByChannel(GroundHit, Loc + FVector(0.0, 0.0, 2000.0), Loc - FVector(0.0, 0.0, 5000.0), ECollisionChannel::ECC_Visibility, Params))
		{
			float64 NewZ = GroundHit.ImpactPoint.Z + ClearanceCm;
			float64 Shift = FMath::Abs(NewZ - Loc.Z);
			MaxShiftCm = FMath::Max(MaxShiftCm, Shift);
			Target.Modify();
			FHitResult SweepHit;
			Spline.SetWorldLocation(FVector(Loc.X, Loc.Y, NewZ), false, SweepHit, true);
			SnappedCount += 1;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("targetCount", Targets.Num());
Report.SetNumberField("snappedCount", SnappedCount);
Report.SetNumberField("maxShiftCm", MaxShiftCm);
UE_LOGFMT(LogAngelscript, Log, "Snapped {} TerrainHugSpline components to terrain height (max shift {}cm).", SnappedCount, MaxShiftCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
