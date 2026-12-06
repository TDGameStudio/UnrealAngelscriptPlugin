/**
 * @version v1
 * @summary Detects collapsed or zero-length USplineMeshComponent segments with coincident endpoints or zero tangents that cause degenerate bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * detect-zero-length-or-collapsed-spline-mesh-segments
 */
/**
 * @begin detect-zero-length-or-collapsed-spline-mesh-segments
 * @summary Scans all USplineMeshComponent instances for near-zero start-to-end distance or zero-length tangents that produce NaN deformation matrices.
 * @topic CodeMode
 */
const float64 MinSegmentLengthCm = 2.0;
const float64 MinTangentLengthCm = 0.5;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 AuditedCount = 0;
int32 CollapsedCount = 0;
FJsonArray CollapsedEntries;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USplineMeshComponent> SplineMeshes;
	Actor.GetComponentsByClass(SplineMeshes);

	for (int32 CompIdx = 0; CompIdx < SplineMeshes.Num(); ++CompIdx)
	{
		USplineMeshComponent Comp = SplineMeshes[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		AuditedCount += 1;
		float64 SpanLen = Comp.GetStartPosition().Distance(Comp.GetEndPosition());
		float64 StartTanLen = Comp.GetStartTangent().Size();
		float64 EndTanLen = Comp.GetEndTangent().Size();
		FVector2D StartScale = Comp.GetStartScale();
		FVector2D EndScale = Comp.GetEndScale();

		bool bCollapsedSpan = SpanLen < MinSegmentLengthCm;
		bool bZeroTangent = StartTanLen < MinTangentLengthCm || EndTanLen < MinTangentLengthCm;
		bool bZeroScale = Math::Abs(StartScale.X) < 0.001 || Math::Abs(StartScale.Y) < 0.001
			|| Math::Abs(EndScale.X) < 0.001 || Math::Abs(EndScale.Y) < 0.001;

		if (bCollapsedSpan || bZeroTangent || bZeroScale)
		{
			CollapsedCount += 1;
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", f"{Comp.GetName()}");
			Entry.SetNumberField("spanLengthCm", SpanLen);
			Entry.SetNumberField("startTangentLength", StartTanLen);
			Entry.SetNumberField("endTangentLength", EndTanLen);
			Entry.SetBoolField("collapsedSpan", bCollapsedSpan);
			Entry.SetBoolField("zeroTangent", bZeroTangent);
			Entry.SetBoolField("zeroCrossSectionScale", bZeroScale);
			CollapsedEntries.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSegments", AuditedCount);
Report.SetNumberField("collapsedSegmentCount", CollapsedCount);
Report.SetArrayField("collapsedSegments", CollapsedEntries);

if (CollapsedCount > 0)
{
	Warning(f"Found {CollapsedCount} collapsed or zero-tangent spline mesh segments out of {AuditedCount} audited.");
}
else
{
	Log(f"Verified {AuditedCount} spline mesh segments with valid non-degenerate spans, tangents, and scales.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
