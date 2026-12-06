/**
 * @version v1
 * @summary Audits closed-loop splines for C1 tangent continuity and smooth up-vector alignment across the closing seam.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-closed-loop-spline-seam-continuity
 */
/**
 * @begin audit-closed-loop-spline-seam-continuity
 * @summary Evaluates tangent and up-vector angles just before and after the wrap-around seam on closed-loop USplineComponent instances.
 * @topic CodeMode
 */
const float64 MaxSeamTangentAngleDeg = 12.0;
const float64 MaxSeamUpAngleDeg = 10.0;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ClosedSplineCount = 0;
int32 SeamDefectCount = 0;
FJsonArray SeamDefects;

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
		if (Spline == nullptr || !Spline.IsClosedLoop())
		{
			continue;
		}

		float64 TotalLen = Spline.GetSplineLength();
		if (TotalLen < 10.0)
		{
			continue;
		}

		ClosedSplineCount += 1;
		float64 EpsilonDist = Math::Min(5.0, TotalLen * 0.01);

		FVector PreTan = Spline.GetDirectionAtDistanceAlongSpline(TotalLen - EpsilonDist, ESplineCoordinateSpace::World).GetSafeNormal();
		FVector PostTan = Spline.GetDirectionAtDistanceAlongSpline(EpsilonDist, ESplineCoordinateSpace::World).GetSafeNormal();
		float64 TanAngleDeg = Math::RadiansToDegrees(Math::Acos(Math::Clamp(FVector::DotProduct(PreTan, PostTan), -1.0, 1.0)));

		FVector PreUp = Spline.GetUpVectorAtDistanceAlongSpline(TotalLen - EpsilonDist, ESplineCoordinateSpace::World).GetSafeNormal();
		FVector PostUp = Spline.GetUpVectorAtDistanceAlongSpline(EpsilonDist, ESplineCoordinateSpace::World).GetSafeNormal();
		float64 UpAngleDeg = Math::RadiansToDegrees(Math::Acos(Math::Clamp(FVector::DotProduct(PreUp, PostUp), -1.0, 1.0)));

		if (TanAngleDeg > MaxSeamTangentAngleDeg || UpAngleDeg > MaxSeamUpAngleDeg)
		{
			SeamDefectCount += 1;
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", f"{Spline.GetName()}");
			Entry.SetNumberField("splineLengthCm", TotalLen);
			Entry.SetNumberField("seamTangentDiscontinuityDeg", TanAngleDeg);
			Entry.SetNumberField("seamUpDiscontinuityDeg", UpAngleDeg);
			SeamDefects.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("closedSplineCount", ClosedSplineCount);
Report.SetNumberField("seamDefectCount", SeamDefectCount);
Report.SetArrayField("seamDefects", SeamDefects);

if (SeamDefectCount > 0)
{
	Warning(f"Found {SeamDefectCount} closed-loop splines with tangent or up-vector discontinuities across the closing seam.");
}
else
{
	Log(f"Verified smooth closing seam continuity on {ClosedSplineCount} closed-loop splines.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
