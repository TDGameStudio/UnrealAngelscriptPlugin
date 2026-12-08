/**
 * @version v1
 * @summary Validates that landscape spline segment and control point paint layer names match registered ULandscapeInfo layers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-spline-paint-layers
 */
/**
 * @begin check-landscape-spline-paint-layers
 * @summary Cross-checks ULandscapeSplineSegment and ULandscapeSplineControlPoint LayerName values against ULandscapeInfo registered paint layers.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape spline paint layer audit.");
}

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 SplineElementsChecked = 0;
FJsonArray InvalidLayerAssignments;

for (int32 ProxyIdx = 0; ProxyIdx < Proxies.Num(); ++ProxyIdx)
{
	ALandscapeProxy Proxy = Proxies[ProxyIdx];
	if (Proxy == nullptr)
	{
		continue;
	}

	ULandscapeInfo LandscapeInfo = Proxy.GetLandscapeInfo();
	ULandscapeSplinesComponent SplinesComp = Proxy.GetSplinesComponent();
	if (LandscapeInfo == nullptr || SplinesComp == nullptr)
	{
		continue;
	}

	TMap<FName, bool> ValidLayerNames;
	TArray<ULandscapeLayerInfoObject> RegisteredLayers;
	LandscapeInfo.GetRegisteredLayerInfos(RegisteredLayers);
	for (int32 LayerIdx = 0; LayerIdx < RegisteredLayers.Num(); ++LayerIdx)
	{
		if (RegisteredLayers[LayerIdx] != nullptr)
		{
			ValidLayerNames.Add(RegisteredLayers[LayerIdx].LayerName, true);
		}
	}

	TArray<ULandscapeSplineSegment> Segments = SplinesComp.GetSegments();
	for (int32 SegIdx = 0; SegIdx < Segments.Num(); ++SegIdx)
	{
		ULandscapeSplineSegment Segment = Segments[SegIdx];
		if (Segment == nullptr || Segment.LayerName == NAME_None)
		{
			continue;
		}

		SplineElementsChecked += 1;
		bool bExists = false;
		if (!ValidLayerNames.Find(Segment.LayerName, bExists))
		{
			FJsonObject Issue;
			Issue.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Issue.SetStringField("elementType", "Segment");
			Issue.SetStringField("elementName", Segment.GetName());
			Issue.SetStringField("missingLayerName", FString::Format("{}", Segment.LayerName));
			InvalidLayerAssignments.AddObject(Issue);
		}
	}

	TArray<ULandscapeSplineControlPoint> ControlPoints = SplinesComp.GetControlPoints();
	for (int32 PtIdx = 0; PtIdx < ControlPoints.Num(); ++PtIdx)
	{
		ULandscapeSplineControlPoint Point = ControlPoints[PtIdx];
		if (Point == nullptr || Point.LayerName == NAME_None)
		{
			continue;
		}

		SplineElementsChecked += 1;
		bool bExists = false;
		if (!ValidLayerNames.Find(Point.LayerName, bExists))
		{
			FJsonObject Issue;
			Issue.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Issue.SetStringField("elementType", "ControlPoint");
			Issue.SetStringField("elementName", Point.GetName());
			Issue.SetStringField("missingLayerName", FString::Format("{}", Point.LayerName));
			InvalidLayerAssignments.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("splineElementsChecked", SplineElementsChecked);
Report.SetNumberField("invalidLayerCount", InvalidLayerAssignments.Num());
Report.SetArrayField("invalidLayerAssignments", InvalidLayerAssignments);

if (InvalidLayerAssignments.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} landscape spline elements referencing unregistered paint layers.", InvalidLayerAssignments.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} landscape spline paint layer assignments against ULandscapeInfo.", SplineElementsChecked);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
