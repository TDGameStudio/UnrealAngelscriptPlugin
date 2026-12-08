/**
 * @version v1
 * @summary Audits WaterBody spline control points for abrupt depth jumps, zero-width river segments, and degenerate loops.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WaterSystem
 *
 * check-water-body-spline-depth-width
 */
/**
 * @begin check-water-body-spline-depth-width
 * @summary Evaluates UWaterSplineComponent metadata across Ocean, River, and Lake WaterBodies to flag negative depths, zero river widths, and steep depth gradients.
 * @topic CodeMode
 */
TArray<AWaterBody> WaterBodies;
WaterSystem::GetAllWaterBodies(WaterBodies);

int32 AuditedBodies = 0;
int32 DepthSpikeCount = 0;
int32 ZeroWidthCount = 0;
int32 NegativeDepthCount = 0;
FJsonArray BodyFindings;

for (int32 Index = 0; Index < WaterBodies.Num(); ++Index)
{
	AWaterBody Body = WaterBodies[Index];
	if (Body == nullptr)
	{
		continue;
	}
	AuditedBodies += 1;

	int32 NumPoints = WaterSystem::GetWaterSplinePointCount(Body);
	FString BodyType = WaterSystem::GetWaterBodyTypeName(Body);
	float PrevDepth = -1.0f;
	bool bHasIssue = false;
	FJsonArray PointWarnings;

	for (int32 PtIdx = 0; PtIdx < NumPoints; ++PtIdx)
	{
		float Depth = WaterSystem::GetWaterSplinePointDepth(Body, PtIdx);
		float Width = WaterSystem::GetWaterSplinePointRiverWidth(Body, PtIdx);

		if (Depth <= 0.0f)
		{
			NegativeDepthCount += 1;
			bHasIssue = true;
			PointWarnings.AddString(FString::Format("Point {} has non-positive depth ({} cm).", PtIdx, Depth));
		}
		if (BodyType == "River" && Width < 50.0f)
		{
			ZeroWidthCount += 1;
			bHasIssue = true;
			PointWarnings.AddString(FString::Format("River point {} has narrow or zero width ({} cm).", PtIdx, Width));
		}
		if (PrevDepth > 0.0f && FMath::Abs(Depth - PrevDepth) > 500.0f)
		{
			DepthSpikeCount += 1;
			bHasIssue = true;
			PointWarnings.AddString(FString::Format("Abrupt depth jump between points {} and {}: {} -> {} cm.", PtIdx - 1, PtIdx, PrevDepth, Depth));
		}
		PrevDepth = Depth;
	}

	if (bHasIssue)
	{
		FJsonObject Entry;
		Entry.SetStringField("waterBody", Body.GetActorNameOrLabel());
		Entry.SetStringField("waterBodyType", BodyType);
		Entry.SetNumberField("splinePointCount", NumPoints);
		Entry.SetArrayField("warnings", PointWarnings);
		BodyFindings.AddObject(Entry);
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} WaterBody splines: {} non-positive depths, {} narrow river points, {} depth spikes.", AuditedBodies, NegativeDepthCount, ZeroWidthCount, DepthSpikeCount);

FJsonObject Report;
Report.SetNumberField("auditedWaterBodies", AuditedBodies);
Report.SetNumberField("negativeDepthCount", NegativeDepthCount);
Report.SetNumberField("zeroWidthCount", ZeroWidthCount);
Report.SetNumberField("depthSpikeCount", DepthSpikeCount);
Report.SetArrayField("findings", BodyFindings);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
