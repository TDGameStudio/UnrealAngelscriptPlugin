/**
 * @version v1
 * @summary Evaluates horizontal curvature along landscape spline segments to flag hairpin turns that fold spline meshes or block vehicles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-spline-sharp-bends
 */
/**
 * @begin check-landscape-spline-sharp-bends
 * @summary Computes local turning radius across consecutive ULandscapeSplineSegment centerline points and flags bends tighter than 600 cm.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape spline bend radius audit.");
}

const float64 MinSafeTurnRadiusCm = 600.0;

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 SegmentsEvaluated = 0;
float64 TightestRadiusCm = 999999.0;
FJsonArray SharpBends;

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
		if (Points.Num() < 3)
		{
			continue;
		}

		SegmentsEvaluated += 1;
		float64 SegMinRadius = 999999.0;

		for (int32 PtIdx = 1; PtIdx < Points.Num() - 1; ++PtIdx)
		{
			FVector A = Points[PtIdx - 1].Center;
			FVector B = Points[PtIdx].Center;
			FVector C = Points[PtIdx + 1].Center;
			A.Z = 0.0;
			B.Z = 0.0;
			C.Z = 0.0;

			FVector AB = B - A;
			FVector BC = C - B;
			float64 LenAB = AB.Size();
			float64 LenBC = BC.Size();
			if (LenAB < 10.0 || LenBC < 10.0)
			{
				continue;
			}

			float64 Dot = FMath::Clamp(AB.GetSafeNormal().DotProduct(BC.GetSafeNormal()), -1.0, 1.0);
			float64 AngleRad = FMath::Acos(Dot);
			if (AngleRad > 0.01)
			{
				float64 AvgStep = 0.5 * (LenAB + LenBC);
				float64 RadiusCm = AvgStep / AngleRad;
				if (RadiusCm < SegMinRadius)
				{
					SegMinRadius = RadiusCm;
				}
			}
		}

		if (SegMinRadius < TightestRadiusCm)
		{
			TightestRadiusCm = SegMinRadius;
		}

		if (SegMinRadius < MinSafeTurnRadiusCm)
		{
			FJsonObject Issue;
			Issue.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Issue.SetStringField("segmentName", Segment.GetName());
			Issue.SetNumberField("minTurnRadiusCm", SegMinRadius);
			SharpBends.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("minSafeTurnRadiusCm", MinSafeTurnRadiusCm);
Report.SetNumberField("segmentsEvaluated", SegmentsEvaluated);
Report.SetNumberField("tightestRadiusCm", TightestRadiusCm);
Report.SetNumberField("sharpBendCount", SharpBends.Num());
Report.SetArrayField("sharpBends", SharpBends);

if (SharpBends.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} landscape spline segments with turning radius below {} cm.", SharpBends.Num(), MinSafeTurnRadiusCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Evaluated {} landscape spline segments; all curves meet minimum turning radius.", SegmentsEvaluated);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
