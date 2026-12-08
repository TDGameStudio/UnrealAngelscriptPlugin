/**
 * @version v1
 * @summary Measures longitudinal pitch grade along landscape road splines to detect roads too steep for wheeled vehicles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-spline-steep-grade
 */
/**
 * @begin check-landscape-spline-steep-grade
 * @summary Computes rise-over-run percentage between consecutive ULandscapeSplineSegment centerline points and flags segments exceeding 22 percent grade.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape spline road grade audit.");
}

const float64 MaxRoadGradePercent = 22.0;

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 SegmentsChecked = 0;
float64 PeakGradePercent = 0.0;
FJsonArray SteepSegments;

for (int32 ProxyIdx = 0; ProxyIdx < Proxies.Num(); ++ProxyIdx)
{
	ALandscapeProxy Proxy = Proxies[ProxyIdx];
	if (Proxy == nullptr)
	{
		continue;
	}

	ULandscapeSplinesComponent SplinesComp = Proxy.GetSplinesComponent();
	if (SplinesComp == nullptr)
	{
		continue;
	}

	TArray<ULandscapeSplineSegment> Segments = SplinesComp.GetSegments();
	for (int32 SegIdx = 0; SegIdx < Segments.Num(); ++SegIdx)
	{
		ULandscapeSplineSegment Segment = Segments[SegIdx];
		if (Segment == nullptr)
		{
			continue;
		}

		TArray<FLandscapeSplineInterpPoint> Points = Segment.GetPoints();
		if (Points.Num() < 2)
		{
			continue;
		}

		SegmentsChecked += 1;
		float64 SegPeakGrade = 0.0;

		for (int32 PtIdx = 1; PtIdx < Points.Num(); ++PtIdx)
		{
			FVector Delta = Points[PtIdx].Center - Points[PtIdx - 1].Center;
			float64 RunXY = FMath::Sqrt(Delta.X * Delta.X + Delta.Y * Delta.Y);
			if (RunXY < 5.0)
			{
				continue;
			}

			float64 GradePercent = (FMath::Abs(Delta.Z) / RunXY) * 100.0;
			if (GradePercent > SegPeakGrade)
			{
				SegPeakGrade = GradePercent;
			}
		}

		if (SegPeakGrade > PeakGradePercent)
		{
			PeakGradePercent = SegPeakGrade;
		}

		if (SegPeakGrade > MaxRoadGradePercent)
		{
			FJsonObject Issue;
			Issue.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Issue.SetStringField("segmentName", Segment.GetName());
			Issue.SetNumberField("peakGradePercent", SegPeakGrade);
			SteepSegments.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("maxRoadGradePercent", MaxRoadGradePercent);
Report.SetNumberField("segmentsChecked", SegmentsChecked);
Report.SetNumberField("peakGradePercent", PeakGradePercent);
Report.SetNumberField("steepSegmentCount", SteepSegments.Num());
Report.SetArrayField("steepSegments", SteepSegments);

if (SteepSegments.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} landscape spline segments exceeding {}% road grade (peak {}%).", SteepSegments.Num(), MaxRoadGradePercent, PeakGradePercent);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} landscape spline segments; peak grade {}% is within vehicle limits.", SegmentsChecked, PeakGradePercent);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
