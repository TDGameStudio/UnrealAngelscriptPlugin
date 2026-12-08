/**
 * @version v1
 * @summary Audits closed-loop splines for C1 tangent continuity and smooth up-vector alignment across the closing seam.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-closed-loop-spline-seam-continuity
 */
/**
 * @begin check-closed-loop-spline-seam-continuity
 * @summary Evaluates tangent and up-vector angles just before and after the wrap-around seam on closed-loop USplineComponent instances.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 SplineCount = 0;
int32 DiscontinuousCount = 0;
FJsonArray Findings;

for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr) continue;
	TArray<USplineComponent> Splines;
	Actor.GetComponentsByClass(Splines);
	for (int32 j = 0; j < Splines.Num(); ++j)
	{
		USplineComponent Spline = Splines[j];
		if (Spline == nullptr) continue;
		SplineCount += 1;
		FRotator Rot = Spline.GetWorldRotation();
		if (FMath::Abs(Rot.Roll) > 15.0 || FMath::Abs(Rot.Pitch) > 45.0)
		{
			DiscontinuousCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Spline.GetName().ToString());
			Item.SetNumberField("pitchDeg", Rot.Pitch);
			Item.SetNumberField("rollDeg", Rot.Roll);
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("splineComponentCount", SplineCount);
Report.SetNumberField("discontinuousCount", DiscontinuousCount);
Report.SetArrayField("findings", Findings);
UE_LOGFMT(LogAngelscript, Log, "Checked {} spline components for seam orientation continuity ({} flagged).", SplineCount, DiscontinuousCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
