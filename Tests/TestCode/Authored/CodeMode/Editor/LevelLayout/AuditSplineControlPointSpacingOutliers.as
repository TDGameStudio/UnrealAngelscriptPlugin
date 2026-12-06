/**
 * @version v1
 * @summary Audits all USplineComponent instances in the level for clustered ultra-short or excessively long control point spans.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-spline-control-point-spacing-outliers
 */
/**
 * @begin audit-spline-control-point-spacing-outliers
 * @summary Measures segment lengths between consecutive spline control points and flags spans shorter than 15 cm or longer than 2500 cm.
 * @topic CodeMode
 */
const float64 MinSafeSpacingCm = 15.0;
const float64 MaxSafeSpacingCm = 2500.0;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 SplineComponentCount = 0;
int32 TooShortSegments = 0;
int32 TooLongSegments = 0;
FJsonArray SpacingOutliers;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USplineComponent> Splines;
	Actor.GetComponentsByClass(Splines);

	for (int32 CompIdx = 0; CompIdx < Splines.Num(); ++CompIdx)
	{
		USplineComponent Spline = Splines[CompIdx];
		if (Spline == nullptr)
		{
			continue;
		}

		SplineComponentCount += 1;
		int32 NumPoints = Spline.GetNumberOfSplinePoints();
		int32 NumSegments = Spline.IsClosedLoop() ? NumPoints : NumPoints - 1;

		for (int32 SegIdx = 0; SegIdx < NumSegments; ++SegIdx)
		{
			int32 NextIdx = (SegIdx + 1) % NumPoints;
			FVector StartPos = Spline.GetLocationAtSplinePoint(SegIdx, ESplineCoordinateSpace::World);
			FVector EndPos = Spline.GetLocationAtSplinePoint(NextIdx, ESplineCoordinateSpace::World);
			float64 DistCm = StartPos.Distance(EndPos);

			if (DistCm < MinSafeSpacingCm || DistCm > MaxSafeSpacingCm)
			{
				FString Kind = DistCm < MinSafeSpacingCm ? "TooShort" : "TooLong";
				if (DistCm < MinSafeSpacingCm)
				{
					TooShortSegments += 1;
				}
				else
				{
					TooLongSegments += 1;
				}

				FJsonObject Entry;
				Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
				Entry.SetStringField("component", f"{Spline.GetName()}");
				Entry.SetNumberField("segmentIndex", SegIdx);
				Entry.SetNumberField("distanceCm", DistCm);
				Entry.SetStringField("outlierKind", Kind);
				SpacingOutliers.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("splineComponentCount", SplineComponentCount);
Report.SetNumberField("minSafeSpacingCm", MinSafeSpacingCm);
Report.SetNumberField("maxSafeSpacingCm", MaxSafeSpacingCm);
Report.SetNumberField("tooShortCount", TooShortSegments);
Report.SetNumberField("tooLongCount", TooLongSegments);
Report.SetArrayField("spacingOutliers", SpacingOutliers);

if (SpacingOutliers.Num() > 0)
{
	Warning(f"Detected {SpacingOutliers.Num()} spline spacing outliers ({TooShortSegments} clustered, {TooLongSegments} overstretched) across {SplineComponentCount} splines.");
}
else
{
	Log(f"Audited {SplineComponentCount} spline components with all control point spans inside [{MinSafeSpacingCm}, {MaxSafeSpacingCm}] cm.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
