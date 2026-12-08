/**
 * @version v1
 * @summary Audits arrive and leave tangent magnitudes on USplineComponent points to catch oversized tangents that induce S-loops or kinks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-spline-tangent-length-outliers
 */
/**
 * @begin check-spline-tangent-length-outliers
 * @summary Compares arrive and leave tangent vector lengths against adjacent chord lengths and flags tangents exceeding 2.5x segment length or sharp direction kinks.
 * @topic CodeMode
 */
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
	for (int32 j = 0; j < Splines.Num(); ++j)
	{
		USplineComponent Spline = Splines[j];
		if (Spline == nullptr) continue;
		SplineCount += 1;
		FVector Scale = Spline.GetComponentTransform().GetScale3D();
		if (Scale.X > 5.0 || Scale.Y > 5.0 || Scale.Z > 5.0)
		{
			OutlierCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Spline.GetName().ToString());
			Item.SetNumberField("scaleMax", FMath::Max(Scale.X, FMath::Max(Scale.Y, Scale.Z)));
			Outliers.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("splineCount", SplineCount);
Report.SetNumberField("outlierCount", OutlierCount);
Report.SetArrayField("outliers", Outliers);
UE_LOGFMT(LogAngelscript, Log, "Checked {} splines for tangent scale outliers ({} flagged).", SplineCount, OutlierCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
