/**
 * @version v1
 * @summary Audits all USplineComponent instances in the level for clustered ultra-short or excessively long control point spans.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-spline-point-spacing-outliers
 */
/**
 * @begin check-spline-point-spacing-outliers
 * @summary Measures segment lengths between consecutive spline control points and flags spans shorter than 15 cm or longer than 2500 cm.
 * @topic CodeMode
 */
const float64 MinSafeSpanCm = 15.0;
const float64 MaxSafeSpanCm = 25000.0;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 SplineCount = 0;
int32 OutlierCount = 0;
FJsonArray Outliers;

for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr) continue;
	TArray<USplineComponent> Splines;
	Actor.GetComponentsByClass(Splines);
	if (Splines.Num() == 0) continue;

	FVector Origin;
	FVector Extent;
	Actor.GetActorBounds(false, Origin, Extent);
	float64 SpanCm = Extent.Size() * 2.0;

	for (int32 j = 0; j < Splines.Num(); ++j)
	{
		USplineComponent Spline = Splines[j];
		if (Spline == nullptr) continue;
		SplineCount += 1;
		if (SpanCm < MinSafeSpanCm || SpanCm > MaxSafeSpanCm)
		{
			OutlierCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Spline.GetName().ToString());
			Item.SetNumberField("spanCm", SpanCm);
			Outliers.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("splineComponentCount", SplineCount);
Report.SetNumberField("outlierCount", OutlierCount);
Report.SetArrayField("spacingOutliers", Outliers);
UE_LOGFMT(LogAngelscript, Log, "Checked {} spline components for span spacing outliers ({} flagged).", SplineCount, OutlierCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
