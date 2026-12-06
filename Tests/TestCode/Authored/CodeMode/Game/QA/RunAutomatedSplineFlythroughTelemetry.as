/**
 * @version v1
 * @summary Sample QA_Flythrough spline tracks at uniform intervals to record nearby actor density and overlapping volume counts along the patrol route.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:PlaytestPatrol
 *
 * run-automated-spline-flythrough-telemetry
 */
/**
 * @begin run-automated-spline-flythrough-telemetry
 * @summary Steps along QA_Flythrough USplineComponents, probes nearby overlapping primitives at each sample point, and exports flythrough telemetry JSON.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for spline flythrough telemetry.");
}

TArray<AActor> TrackActors;
GetAllActorsOfClassWithTag(n"QA_Flythrough", TrackActors);

const int32 SamplesPerTrack = 12;
const float DensityProbeRadius = 400.0f;
FJsonArray Samples;
int32 PeakOverlapCount = 0;

for (int32 TrackIdx = 0; TrackIdx < TrackActors.Num(); ++TrackIdx)
{
	AActor TrackActor = TrackActors[TrackIdx];
	if (TrackActor == nullptr)
	{
		continue;
	}

	TArray<USplineComponent> Splines;
	TrackActor.GetComponentsByClass(Splines);
	for (int32 SplineIdx = 0; SplineIdx < Splines.Num(); ++SplineIdx)
	{
		USplineComponent Spline = Splines[SplineIdx];
		if (Spline == nullptr)
		{
			continue;
		}

		float Length = Spline.GetSplineLength();
		for (int32 Step = 0; Step < SamplesPerTrack; ++Step)
		{
			float Alpha = SamplesPerTrack > 1 ? float(Step) / float(SamplesPerTrack - 1) : 0.0f;
			FVector SampleLoc = Spline.GetLocationAtDistanceAlongSpline(Length * Alpha, ESplineCoordinateSpace::World);

			TArray<FOverlapResult> Overlaps;
			FCollisionQueryParams Params;
			Params.AddIgnoredActor(TrackActor);
			FCollisionShape Sphere = FCollisionShape::MakeSphere(DensityProbeRadius);
			System::OverlapMultiByChannel(Overlaps, SampleLoc, FQuat::Identity, ECollisionChannel::ECC_WorldDynamic, Sphere, Params);

			if (Overlaps.Num() > PeakOverlapCount)
			{
				PeakOverlapCount = Overlaps.Num();
			}

			FJsonObject SampleObj;
			SampleObj.SetStringField("track", TrackActor.GetActorNameOrLabel());
			SampleObj.SetNumberField("step", Step);
			SampleObj.SetNumberField("distanceCm", Length * Alpha);
			SampleObj.SetNumberField("nearbyOverlaps", Overlaps.Num());
			Samples.AddObject(SampleObj);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("trackCount", TrackActors.Num());
Report.SetNumberField("sampleCount", Samples.Num());
Report.SetNumberField("peakOverlapCount", PeakOverlapCount);
Report.SetArrayField("samples", Samples);

FString OutPath = FPaths::ProjectSavedDir() + "QAReports/SplineFlythroughTelemetry.json";
FFileHelper::SaveStringToFile(Report.SaveToString(false), OutPath);
Report.SetStringField("reportPath", OutPath);

Log(f"Spline flythrough collected {Samples.Num()} samples across {TrackActors.Num()} tracks (peak overlaps: {PeakOverlapCount}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
