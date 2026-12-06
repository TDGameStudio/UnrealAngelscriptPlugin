/**
 * @version v1
 * @summary Computes discrete curvature along pipe and track splines to flag bends tighter than the minimum physical bend radius.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-spline-pipe-minimum-bend-radius-clearance
 */
/**
 * @begin audit-spline-pipe-minimum-bend-radius-clearance
 * @summary Evaluates osculating circle radius from consecutive tangent samples along PipeSpline actors and flags bends tighter than 85 cm radius.
 * @topic CodeMode
 */
const float64 MinAllowedBendRadiusCm = 85.0;
const float64 SampleStepCm = 40.0;

TArray<AActor> PipeActors;
GetAllActorsOfClassWithTag(n"PipeSpline", PipeActors);

int32 AuditedPipes = 0;
int32 TightBendViolations = 0;
FJsonArray TightBends;

for (int32 ActorIdx = 0; ActorIdx < PipeActors.Num(); ++ActorIdx)
{
	AActor Actor = PipeActors[ActorIdx];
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

		float64 TotalLen = Spline.GetSplineLength();
		if (TotalLen < SampleStepCm * 2.0)
		{
			continue;
		}

		AuditedPipes += 1;
		int32 StepCount = Math::Clamp(int32(TotalLen / SampleStepCm), 2, 500);
		float64 Ds = TotalLen / float64(StepCount);

		float64 MinObservedRadius = 1000000.0;
		float64 WorstDistCm = 0.0;

		for (int32 StepIdx = 0; StepIdx < StepCount; ++StepIdx)
		{
			float64 DistA = float64(StepIdx) * Ds;
			float64 DistB = float64(StepIdx + 1) * Ds;
			FVector DirA = Spline.GetDirectionAtDistanceAlongSpline(DistA, ESplineCoordinateSpace::World).GetSafeNormal();
			FVector DirB = Spline.GetDirectionAtDistanceAlongSpline(DistB, ESplineCoordinateSpace::World).GetSafeNormal();

			float64 AngleRad = Math::Acos(Math::Clamp(FVector::DotProduct(DirA, DirB), -1.0, 1.0));
			if (AngleRad > 0.0001)
			{
				float64 RadiusCm = Ds / AngleRad;
				if (RadiusCm < MinObservedRadius)
				{
					MinObservedRadius = RadiusCm;
					WorstDistCm = (DistA + DistB) * 0.5;
				}
			}
		}

		if (MinObservedRadius < MinAllowedBendRadiusCm)
		{
			TightBendViolations += 1;
			Warning(f"{Actor.GetActorNameOrLabel()} pipe bend radius {MinObservedRadius} cm at {WorstDistCm} cm is tighter than {MinAllowedBendRadiusCm} cm.");

			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", f"{Spline.GetName()}");
			Entry.SetNumberField("minObservedRadiusCm", MinObservedRadius);
			Entry.SetNumberField("distanceAlongSplineCm", WorstDistCm);
			Entry.SetNumberField("requiredMinRadiusCm", MinAllowedBendRadiusCm);
			TightBends.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedPipeSplines", AuditedPipes);
Report.SetNumberField("minAllowedBendRadiusCm", MinAllowedBendRadiusCm);
Report.SetNumberField("tightBendViolationCount", TightBendViolations);
Report.SetArrayField("tightBends", TightBends);

Log(f"Audited bend radius across {AuditedPipes} pipe splines; flagged {TightBendViolations} tight-bend pinching risks.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
