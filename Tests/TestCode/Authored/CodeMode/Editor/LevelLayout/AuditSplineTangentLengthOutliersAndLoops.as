/**
 * @version v1
 * @summary Audits arrive and leave tangent magnitudes on USplineComponent points to catch oversized tangents that induce S-loops or kinks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-spline-tangent-length-outliers-and-loops
 */
/**
 * @begin audit-spline-tangent-length-outliers-and-loops
 * @summary Compares arrive and leave tangent vector lengths against adjacent chord lengths and flags tangents exceeding 2.5x segment length or sharp direction kinks.
 * @topic CodeMode
 */
const float64 MaxTangentToChordRatio = 2.5;
const float64 MinTangentAlignmentDot = 0.7;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 AuditedSplines = 0;
int32 OversizedTangents = 0;
int32 SharpKinks = 0;
FJsonArray TangentOutliers;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USplineComponent> Splines;
	Actor.GetComponentsByClass(Splines);

	for (int32 CompIdx = 0; CompIdx < Splines.Num(); ++CompIdx)
	{
		USplineComponent Spline = Splines[CompIdx];
		if (Spline == nullptr)
		{
			continue;
		}

		int32 NumPoints = Spline.GetNumberOfSplinePoints();
		if (NumPoints < 2)
		{
			continue;
		}

		AuditedSplines += 1;

		for (int32 PtIdx = 0; PtIdx < NumPoints; ++PtIdx)
		{
			FVector Arrive = Spline.GetArriveTangentAtSplinePoint(PtIdx, ESplineCoordinateSpace::World);
			FVector Leave = Spline.GetLeaveTangentAtSplinePoint(PtIdx, ESplineCoordinateSpace::World);
			float64 ArriveLen = Arrive.Size();
			float64 LeaveLen = Leave.Size();

			float64 ChordLen = 0.0;
			if (PtIdx + 1 < NumPoints)
			{
				FVector P0 = Spline.GetLocationAtSplinePoint(PtIdx, ESplineCoordinateSpace::World);
				FVector P1 = Spline.GetLocationAtSplinePoint(PtIdx + 1, ESplineCoordinateSpace::World);
				ChordLen = P0.Distance(P1);
			}
			else if (PtIdx > 0)
			{
				FVector P0 = Spline.GetLocationAtSplinePoint(PtIdx - 1, ESplineCoordinateSpace::World);
				FVector P1 = Spline.GetLocationAtSplinePoint(PtIdx, ESplineCoordinateSpace::World);
				ChordLen = P0.Distance(P1);
			}

			float64 Ratio = ChordLen > 1.0 ? Math::Max(ArriveLen, LeaveLen) / ChordLen : 0.0;
			float64 AlignDot = 1.0;
			if (ArriveLen > 0.01 && LeaveLen > 0.01)
			{
				AlignDot = FVector::DotProduct(Arrive.GetSafeNormal(), Leave.GetSafeNormal());
			}

			bool bOversized = Ratio > MaxTangentToChordRatio;
			bool bKink = AlignDot < MinTangentAlignmentDot;
			if (bOversized || bKink)
			{
				if (bOversized)
				{
					OversizedTangents += 1;
				}
				if (bKink)
				{
					SharpKinks += 1;
				}

				FJsonObject Entry;
				Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
				Entry.SetStringField("component", f"{Spline.GetName()}");
				Entry.SetNumberField("pointIndex", PtIdx);
				Entry.SetNumberField("tangentToChordRatio", Ratio);
				Entry.SetNumberField("arriveLeaveDot", AlignDot);
				Entry.SetBoolField("oversizedTangent", bOversized);
				Entry.SetBoolField("sharpKink", bKink);
				TangentOutliers.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSplines", AuditedSplines);
Report.SetNumberField("oversizedTangentCount", OversizedTangents);
Report.SetNumberField("sharpKinkCount", SharpKinks);
Report.SetArrayField("tangentOutliers", TangentOutliers);

if (TangentOutliers.Num() > 0)
{
	Warning(f"Found {OversizedTangents} oversized spline tangents and {SharpKinks} sharp tangent kinks across {AuditedSplines} splines.");
}
else
{
	Log(f"Audited {AuditedSplines} splines with well-proportioned, continuous tangents.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
