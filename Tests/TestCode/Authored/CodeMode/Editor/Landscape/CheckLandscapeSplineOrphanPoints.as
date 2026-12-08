/**
 * @version v1
 * @summary Detects orphaned landscape spline control points with zero connected segments and degenerate zero-length spline segments.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-spline-orphan-points
 */
/**
 * @begin check-landscape-spline-orphan-points
 * @summary Inspects ULandscapeSplinesComponent control points and segments to flag disconnected orphan points and zero-length degenerate segments.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape spline orphan audit.");
}

const float64 MinSegmentLengthCm = 25.0;

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 TotalControlPoints = 0;
int32 TotalSegments = 0;
FJsonArray OrphanControlPoints;
FJsonArray DegenerateSegments;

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

	TArray<ULandscapeSplineControlPoint> ControlPoints = SplinesComp.GetControlPoints();
	for (int32 PtIdx = 0; PtIdx < ControlPoints.Num(); ++PtIdx)
	{
		ULandscapeSplineControlPoint Point = ControlPoints[PtIdx];
		if (Point == nullptr)
		{
			continue;
		}

		TotalControlPoints += 1;
		if (Point.ConnectedSegments.Num() == 0)
		{
			FJsonObject Entry;
			Entry.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Entry.SetStringField("controlPointName", Point.GetName());
			Entry.SetNumberField("localX", Point.Location.X);
			Entry.SetNumberField("localY", Point.Location.Y);
			Entry.SetNumberField("localZ", Point.Location.Z);
			OrphanControlPoints.AddObject(Entry);
		}
	}

	TArray<ULandscapeSplineSegment> Segments = SplinesComp.GetSegments();
	for (int32 SegIdx = 0; SegIdx < Segments.Num(); ++SegIdx)
	{
		ULandscapeSplineSegment Segment = Segments[SegIdx];
		if (Segment == nullptr)
		{
			continue;
		}

		TotalSegments += 1;
		ULandscapeSplineControlPoint StartPt = Segment.Connections[0].ControlPoint;
		ULandscapeSplineControlPoint EndPt = Segment.Connections[1].ControlPoint;

		bool bBrokenConn = (StartPt == nullptr) || (EndPt == nullptr) || (StartPt == EndPt);
		float64 DistCm = bBrokenConn ? 0.0 : StartPt.Location.Distance(EndPt.Location);

		if (bBrokenConn || DistCm < MinSegmentLengthCm)
		{
			FJsonObject Entry;
			Entry.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Entry.SetStringField("segmentName", Segment.GetName());
			Entry.SetBoolField("brokenConnection", bBrokenConn);
			Entry.SetNumberField("endpointDistanceCm", DistCm);
			DegenerateSegments.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalControlPoints", TotalControlPoints);
Report.SetNumberField("totalSegments", TotalSegments);
Report.SetNumberField("orphanControlPointCount", OrphanControlPoints.Num());
Report.SetNumberField("degenerateSegmentCount", DegenerateSegments.Num());
Report.SetArrayField("orphanControlPoints", OrphanControlPoints);
Report.SetArrayField("degenerateSegments", DegenerateSegments);

if (OrphanControlPoints.Num() > 0 || DegenerateSegments.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} orphaned spline control points and {} degenerate segments.", OrphanControlPoints.Num(), DegenerateSegments.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} control points and {} segments with clean spline topology.", TotalControlPoints, TotalSegments);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
