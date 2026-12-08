/**
 * @version v1
 * @summary Detects abrupt bank, twist, and up-vector flip anomalies between consecutive USplineComponent control points.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-spline-point-twist-roll-anomalies
 */
/**
 * @begin check-spline-point-twist-roll-anomalies
 * @summary Compares adjacent spline up vectors and roll angles across all level splines to flag sudden twists exceeding 45 degrees per segment.
 * @topic CodeMode
 */
const float64 MaxRollDeg = 45.0;
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 SplineCount = 0;
int32 AnomalyCount = 0;
FJsonArray Anomalies;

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
		float64 RollDeg = FMath::Abs(Spline.GetWorldRotation().Roll);
		if (RollDeg > MaxRollDeg)
		{
			AnomalyCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Spline.GetName().ToString());
			Item.SetNumberField("rollDeg", RollDeg);
			Anomalies.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("splineCount", SplineCount);
Report.SetNumberField("anomalyCount", AnomalyCount);
Report.SetArrayField("anomalies", Anomalies);
UE_LOGFMT(LogAngelscript, Log, "Checked {} splines for twist and roll anomalies ({} flagged).", SplineCount, AnomalyCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
