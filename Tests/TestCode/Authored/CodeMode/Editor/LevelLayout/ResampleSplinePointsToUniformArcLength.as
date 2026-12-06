/**
 * @version v1
 * @summary Resamples tagged USplineComponent curves into evenly spaced control points at a fixed arc-length interval.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * resample-spline-points-to-uniform-arc-length
 */
/**
 * @begin resample-spline-points-to-uniform-arc-length
 * @summary Samples locations along ResampleTarget splines at 250 cm arc-length steps, rebuilds uniform control points, and updates each spline cleanly.
 * @topic CodeMode
 */
const float64 TargetStepCm = 250.0;

TArray<AActor> ResampleActors;
GetAllActorsOfClassWithTag(n"ResampleTarget", ResampleActors);

int32 ResampledSplines = 0;
FJsonArray ResampleEntries;

for (int32 ActorIdx = 0; ActorIdx < ResampleActors.Num(); ++ActorIdx)
{
	AActor Actor = ResampleActors[ActorIdx];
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

		float64 TotalLen = Spline.GetSplineLength();
		if (TotalLen < TargetStepCm * 2.0)
		{
			continue;
		}

		int32 OldPointCount = Spline.GetNumberOfSplinePoints();
		bool bWasClosed = Spline.IsClosedLoop();
		int32 NewSegments = Math::Max(int32(Math::RoundToInt(TotalLen / TargetStepCm)), 2);
		float64 ActualStep = TotalLen / float64(NewSegments);
		int32 NewPointCount = bWasClosed ? NewSegments : NewSegments + 1;

		TArray<FVector> SampledLocations;
		for (int32 PtIdx = 0; PtIdx < NewPointCount; ++PtIdx)
		{
			float64 Dist = float64(PtIdx) * ActualStep;
			SampledLocations.Add(Spline.GetLocationAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::World));
		}

		Actor.Modify();
		Spline.Modify();
		Spline.ClearSplinePoints(false);
		for (int32 PtIdx = 0; PtIdx < SampledLocations.Num(); ++PtIdx)
		{
			Spline.AddSplinePoint(SampledLocations[PtIdx], ESplineCoordinateSpace::World, false);
		}
		Spline.SetClosedLoop(bWasClosed, false);
		Spline.UpdateSpline();

		ResampledSplines += 1;
		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetStringField("component", f"{Spline.GetName()}");
		Entry.SetNumberField("splineLengthCm", TotalLen);
		Entry.SetNumberField("oldPointCount", OldPointCount);
		Entry.SetNumberField("newPointCount", NewPointCount);
		Entry.SetNumberField("uniformStepCm", ActualStep);
		ResampleEntries.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("candidateActors", ResampleActors.Num());
Report.SetNumberField("targetStepCm", TargetStepCm);
Report.SetNumberField("resampledSplineCount", ResampledSplines);
Report.SetArrayField("resampledSplines", ResampleEntries);

Log(f"Resampled {ResampledSplines} splines to uniform ~{TargetStepCm} cm arc-length spacing.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
