/**
 * @version v1
 * @summary Samples landscape spline centerlines against actual terrain elevation to detect floating roads or buried deformation seams.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-spline-deform-seams
 */
/**
 * @begin check-landscape-spline-deform-seams
 * @summary Compares ULandscapeSplineSegment interpolated centerline heights against ALandscapeProxy::GetHeightAtLocation to flag vertical gaps exceeding 15 cm.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape spline terrain seam audit.");
}

const float64 MaxSeamOffsetCm = 15.0;

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 SamplePointsEvaluated = 0;
float64 MaxObservedOffsetCm = 0.0;
FJsonArray DeformationSeams;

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

	FTransform SplineWorldTransform = SplinesComp.GetComponentTransform();
	TArray<ULandscapeSplineSegment> Segments = SplinesComp.GetSegments();

	for (int32 SegIdx = 0; SegIdx < Segments.Num(); ++SegIdx)
	{
		ULandscapeSplineSegment Segment = Segments[SegIdx];
		if (Segment == nullptr || (!Segment.bRaiseTerrain && !Segment.bLowerTerrain))
		{
			continue;
		}

		TArray<FLandscapeSplineInterpPoint> Points = Segment.GetPoints();
		float64 WorstSegmentDelta = 0.0;
		FVector WorstWorldPos = FVector::ZeroVector;

		for (int32 PtIdx = 0; PtIdx < Points.Num(); ++PtIdx)
		{
			SamplePointsEvaluated += 1;
			FVector WorldPos = SplineWorldTransform.TransformPosition(Points[PtIdx].Center);
			TOptional<float32> TerrainHeight = Proxy.GetHeightAtLocation(WorldPos);
			if (!TerrainHeight.IsSet())
			{
				continue;
			}

			float64 DeltaCm = FMath::Abs(WorldPos.Z - float64(TerrainHeight.GetValue()));
			if (DeltaCm > WorstSegmentDelta)
			{
				WorstSegmentDelta = DeltaCm;
				WorstWorldPos = WorldPos;
			}
			if (DeltaCm > MaxObservedOffsetCm)
			{
				MaxObservedOffsetCm = DeltaCm;
			}
		}

		if (WorstSegmentDelta > MaxSeamOffsetCm)
		{
			FJsonObject Issue;
			Issue.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Issue.SetStringField("segmentName", Segment.GetName());
			Issue.SetNumberField("maxVerticalGapCm", WorstSegmentDelta);
			Issue.SetNumberField("sampleX", WorstWorldPos.X);
			Issue.SetNumberField("sampleY", WorstWorldPos.Y);
			Issue.SetNumberField("sampleZ", WorstWorldPos.Z);
			DeformationSeams.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("maxSeamOffsetCm", MaxSeamOffsetCm);
Report.SetNumberField("samplePointsEvaluated", SamplePointsEvaluated);
Report.SetNumberField("maxObservedOffsetCm", MaxObservedOffsetCm);
Report.SetNumberField("seamViolationCount", DeformationSeams.Num());
Report.SetArrayField("deformationSeams", DeformationSeams);

if (DeformationSeams.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} landscape spline segments with terrain deformation seams exceeding {} cm.", DeformationSeams.Num(), MaxSeamOffsetCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} spline sample points against terrain height with zero seam violations.", SamplePointsEvaluated);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
