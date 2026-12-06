/**
 * @version v1
 * @summary Audits StartRoll and EndRoll continuity across chained USplineMeshComponent segments to detect twisted seams.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-spline-mesh-start-end-roll-twist-discontinuity
 */
/**
 * @begin audit-spline-mesh-start-end-roll-twist-discontinuity
 * @summary Checks internal roll twist per USplineMeshComponent and seam roll deltas between consecutive segments on the same actor.
 * @topic CodeMode
 */
const float64 MaxInternalTwistRad = 1.0472;
const float64 MaxSeamRollGapRad = 0.0873;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 AuditedSegments = 0;
int32 HighTwistSegments = 0;
int32 SeamMismatchCount = 0;
FJsonArray RollIssues;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USplineMeshComponent> SplineMeshes;
	Actor.GetComponentsByClass(SplineMeshes);
	if (SplineMeshes.Num() == 0)
	{
		continue;
	}

	for (int32 CompIdx = 0; CompIdx < SplineMeshes.Num(); ++CompIdx)
	{
		USplineMeshComponent Comp = SplineMeshes[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		AuditedSegments += 1;
		float64 StartRoll = Comp.GetStartRoll();
		float64 EndRoll = Comp.GetEndRoll();
		float64 InternalTwist = Math::Abs(EndRoll - StartRoll);

		if (InternalTwist > MaxInternalTwistRad)
		{
			HighTwistSegments += 1;
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", f"{Comp.GetName()}");
			Entry.SetStringField("issue", "ExcessiveInternalTwist");
			Entry.SetNumberField("twistDegrees", Math::RadiansToDegrees(InternalTwist));
			RollIssues.AddObject(Entry);
		}

		if (CompIdx + 1 < SplineMeshes.Num())
		{
			USplineMeshComponent NextComp = SplineMeshes[CompIdx + 1];
			if (NextComp != nullptr)
			{
				float64 EndpointGap = Comp.GetEndPosition().Distance(NextComp.GetStartPosition());
				if (EndpointGap < 5.0)
				{
					float64 SeamDelta = Math::Abs(EndRoll - NextComp.GetStartRoll());
					if (SeamDelta > MaxSeamRollGapRad)
					{
						SeamMismatchCount += 1;
						FJsonObject Entry;
						Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
						Entry.SetStringField("component", f"{Comp.GetName()}");
						Entry.SetStringField("nextComponent", f"{NextComp.GetName()}");
						Entry.SetStringField("issue", "SeamRollDiscontinuity");
						Entry.SetNumberField("rollGapDegrees", Math::RadiansToDegrees(SeamDelta));
						RollIssues.AddObject(Entry);
					}
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSegments", AuditedSegments);
Report.SetNumberField("highTwistSegmentCount", HighTwistSegments);
Report.SetNumberField("seamMismatchCount", SeamMismatchCount);
Report.SetArrayField("rollIssues", RollIssues);

if (RollIssues.Num() > 0)
{
	Warning(f"Detected {HighTwistSegments} heavily twisted spline mesh segments and {SeamMismatchCount} seam roll discontinuities.");
}
else
{
	Log(f"Verified smooth roll continuity across {AuditedSegments} spline mesh segments.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
