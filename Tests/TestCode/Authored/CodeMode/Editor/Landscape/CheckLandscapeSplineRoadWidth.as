/**
 * @version v1
 * @summary Audits landscape spline road widths and side falloffs across connected control points to catch abrupt road width kinks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-spline-road-width
 */
/**
 * @begin check-landscape-spline-road-width
 * @summary Traverses ULandscapeSplinesComponent segments and compares start and end ULandscapeSplineControlPoint widths for discontinuities exceeding 35 percent.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape spline road width audit.");
}

const float32 MaxWidthRatioJump = 1.35f;
const float32 MinDrivableWidthCm = 250.0f;

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 SegmentsChecked = 0;
FJsonArray WidthAnomalies;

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

		SegmentsChecked += 1;
		ULandscapeSplineControlPoint StartPt = Segment.Connections[0].ControlPoint;
		ULandscapeSplineControlPoint EndPt = Segment.Connections[1].ControlPoint;
		if (StartPt == nullptr || EndPt == nullptr)
		{
			continue;
		}

		float32 StartWidth = StartPt.Width;
		float32 EndWidth = EndPt.Width;
		float32 MinW = FMath::Min(StartWidth, EndWidth);
		float32 MaxW = FMath::Max(StartWidth, EndWidth);
		float32 Ratio = MinW > 1.0f ? (MaxW / MinW) : 999.0f;

		bool bTooNarrow = MinW < MinDrivableWidthCm;
		bool bAbruptJump = Ratio > MaxWidthRatioJump;
		bool bZeroFalloff = StartPt.SideFalloff <= 0.0f || EndPt.SideFalloff <= 0.0f;

		if (bTooNarrow || bAbruptJump || bZeroFalloff)
		{
			FJsonObject Issue;
			Issue.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Issue.SetStringField("segmentName", Segment.GetName());
			Issue.SetNumberField("startWidthCm", StartWidth);
			Issue.SetNumberField("endWidthCm", EndWidth);
			Issue.SetNumberField("widthRatio", Ratio);
			Issue.SetBoolField("tooNarrow", bTooNarrow);
			Issue.SetBoolField("abruptWidthJump", bAbruptJump);
			Issue.SetBoolField("zeroSideFalloff", bZeroFalloff);
			WidthAnomalies.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("segmentsChecked", SegmentsChecked);
Report.SetNumberField("widthAnomalyCount", WidthAnomalies.Num());
Report.SetArrayField("widthAnomalies", WidthAnomalies);

if (WidthAnomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} landscape spline segments with narrow widths, abrupt jumps, or zero falloff.", WidthAnomalies.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} landscape spline segments with consistent road widths.", SegmentsChecked);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
