/**
 * @version v1
 * @summary Audits landscape spline segments for missing static mesh references, zero mesh scales, or invalid road collision profiles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-spline-missing-meshes
 */
/**
 * @begin check-landscape-spline-missing-meshes
 * @summary Inspects ULandscapeSplineSegment SplineMeshes entries and flags null meshes, degenerate scales, or NoCollision road decks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape spline segment mesh audit.");
}

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 SegmentsInspected = 0;
int32 MeshEntriesInspected = 0;
FJsonArray MeshIssues;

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

		SegmentsInspected += 1;
		for (int32 EntryIdx = 0; EntryIdx < Segment.SplineMeshes.Num(); ++EntryIdx)
		{
			FLandscapeSplineMeshEntry Entry = Segment.SplineMeshes[EntryIdx];
			MeshEntriesInspected += 1;

			bool bNullMesh = Entry.Mesh == nullptr;
			bool bZeroScale = Entry.Scale.X <= 0.001 || Entry.Scale.Y <= 0.001 || Entry.Scale.Z <= 0.001;
			bool bMissingCollision = Segment.BodyInstance.GetCollisionProfileName() == FName("NoCollision");

			if (bNullMesh || bZeroScale || bMissingCollision)
			{
				FJsonObject Issue;
				Issue.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
				Issue.SetStringField("segmentName", Segment.GetName());
				Issue.SetNumberField("meshEntryIndex", EntryIdx);
				Issue.SetBoolField("nullMesh", bNullMesh);
				Issue.SetBoolField("zeroScale", bZeroScale);
				Issue.SetBoolField("noCollisionProfile", bMissingCollision);
				MeshIssues.AddObject(Issue);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("segmentsInspected", SegmentsInspected);
Report.SetNumberField("meshEntriesInspected", MeshEntriesInspected);
Report.SetNumberField("meshIssueCount", MeshIssues.Num());
Report.SetArrayField("meshIssues", MeshIssues);

if (MeshIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} landscape spline mesh assignment or collision issues.", MeshIssues.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} landscape spline mesh entries across {} segments.", MeshEntriesInspected, SegmentsInspected);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
