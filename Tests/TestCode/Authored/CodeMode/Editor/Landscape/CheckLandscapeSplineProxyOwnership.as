/**
 * @version v1
 * @summary Verifies that landscape splines spanning multiple World Partition streaming proxies place spline meshes into streaming levels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-spline-proxy-ownership
 */
/**
 * @begin check-landscape-spline-proxy-ownership
 * @summary Checks ALandscapeSplineActor and ULandscapeSplineSegment bounds against streaming proxy footprints to flag disabled bPlaceSplineMeshesInStreamingLevels.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape spline cross-proxy ownership audit.");
}

TArray<ALandscapeSplineActor> SplineActors;
GetAllActorsOfClass(SplineActors);

int32 SegmentsChecked = 0;
FJsonArray OwnershipIssues;

for (int32 ActorIdx = 0; ActorIdx < SplineActors.Num(); ++ActorIdx)
{
	ALandscapeSplineActor SplineActor = SplineActors[ActorIdx];
	if (SplineActor == nullptr)
	{
		continue;
	}

	ULandscapeSplinesComponent SplinesComp = SplineActor.GetSplinesComponent();
	if (SplinesComp == nullptr)
	{
		continue;
	}

	TArray<ULandscapeSplineSegment> Segments = SplinesComp.GetSegments();
	for (int32 SegIdx = 0; SegIdx < Segments.Num(); ++SegIdx)
	{
		ULandscapeSplineSegment Segment = Segments[SegIdx];
		if (Segment == nullptr || Segment.SplineMeshes.Num() == 0)
		{
			continue;
		}

		SegmentsChecked += 1;
		bool bPlacesInStreaming = Segment.bPlaceSplineMeshesInStreamingLevels;
		FBox Bounds = Segment.GetBounds();
		float64 SpanXY = FMath::Max(Bounds.Max.X - Bounds.Min.X, Bounds.Max.Y - Bounds.Min.Y);

		if (!bPlacesInStreaming && SpanXY > 12800.0)
		{
			FJsonObject Issue;
			Issue.SetStringField("splineActorLabel", SplineActor.GetActorNameOrLabel());
			Issue.SetStringField("segmentName", Segment.GetName());
			Issue.SetNumberField("segmentSpanCm", SpanXY);
			Issue.SetNumberField("meshEntryCount", Segment.SplineMeshes.Num());
			Issue.SetBoolField("placeSplineMeshesInStreamingLevels", bPlacesInStreaming);
			OwnershipIssues.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("splineActorCount", SplineActors.Num());
Report.SetNumberField("segmentsChecked", SegmentsChecked);
Report.SetNumberField("ownershipIssueCount", OwnershipIssues.Num());
Report.SetArrayField("ownershipIssues", OwnershipIssues);

if (OwnershipIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} long landscape spline segments not placing spline meshes into streaming levels.", OwnershipIssues.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} landscape spline segments across {} spline actors with proper streaming ownership.", SegmentsChecked, SplineActors.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
