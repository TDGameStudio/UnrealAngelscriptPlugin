/**
 * @version v1
 * @summary Detects abrupt bank, twist, and up-vector flip anomalies between consecutive USplineComponent control points.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-spline-point-twist-and-roll-anomalies
 */
/**
 * @begin audit-spline-point-twist-and-roll-anomalies
 * @summary Compares adjacent spline up vectors and roll angles across all level splines to flag sudden twists exceeding 45 degrees per segment.
 * @topic CodeMode
 */
const float64 MaxSegmentTwistDeg = 45.0;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 AuditedSplines = 0;
int32 AnomalyCount = 0;
FJsonArray TwistAnomalies;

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
		int32 NumSegments = Spline.IsClosedLoop() ? NumPoints : NumPoints - 1;

		for (int32 PointIdx = 0; PointIdx < NumSegments; ++PointIdx)
		{
			int32 NextIdx = (PointIdx + 1) % NumPoints;
			FVector UpA = Spline.GetUpVectorAtSplinePoint(PointIdx, ESplineCoordinateSpace::World).GetSafeNormal();
			FVector UpB = Spline.GetUpVectorAtSplinePoint(NextIdx, ESplineCoordinateSpace::World).GetSafeNormal();

			float64 DotVal = Math::Clamp(FVector::DotProduct(UpA, UpB), -1.0, 1.0);
			float64 AngleDeg = Math::RadiansToDegrees(Math::Acos(DotVal));
			float64 RollA = Spline.GetRollAtSplinePoint(PointIdx, ESplineCoordinateSpace::Local);
			float64 RollB = Spline.GetRollAtSplinePoint(NextIdx, ESplineCoordinateSpace::Local);

			if (AngleDeg > MaxSegmentTwistDeg)
			{
				AnomalyCount += 1;
				FJsonObject Entry;
				Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
				Entry.SetStringField("component", f"{Spline.GetName()}");
				Entry.SetNumberField("pointIndex", PointIdx);
				Entry.SetNumberField("upVectorDeltaDeg", AngleDeg);
				Entry.SetNumberField("startRollDeg", RollA);
				Entry.SetNumberField("endRollDeg", RollB);
				Entry.SetBoolField("invertedUpFlip", DotVal < 0.0);
				TwistAnomalies.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSplines", AuditedSplines);
Report.SetNumberField("maxSegmentTwistDeg", MaxSegmentTwistDeg);
Report.SetNumberField("twistAnomalyCount", AnomalyCount);
Report.SetArrayField("twistAnomalies", TwistAnomalies);

if (AnomalyCount > 0)
{
	Warning(f"Found {AnomalyCount} spline segments with abrupt up-vector twist exceeding {MaxSegmentTwistDeg} degrees.");
}
else
{
	Log(f"Audited {AuditedSplines} splines with smooth bank and roll transitions.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
