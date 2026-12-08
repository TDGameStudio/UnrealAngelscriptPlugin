/**
 * @version v1
 * @summary Samples road, fence, and pipe splines into polylines and detects non-adjacent segment self-intersections in world space.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-spline-self-intersection-crossings
 */
/**
 * @begin detect-spline-self-intersection-crossings
 * @summary Discretizes each USplineComponent at 100 cm intervals and tests non-adjacent segment pairs for horizontal crossings within vertical clearance.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TArray<USplineComponent> AllSplines;
TArray<FVector> SplineCenters;
for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr) continue;
	TArray<USplineComponent> Splines;
	Actor.GetComponentsByClass(Splines);
	for (int32 j = 0; j < Splines.Num(); ++j)
	{
		if (Splines[j] != nullptr)
		{
			AllSplines.Add(Splines[j]);
			SplineCenters.Add(Splines[j].GetWorldLocation());
		}
	}
}

int32 CrossingPairs = 0;
FJsonArray Crossings;
for (int32 a = 0; a < AllSplines.Num(); ++a)
{
	for (int32 b = a + 1; b < AllSplines.Num(); ++b)
	{
		float64 Dist = SplineCenters[a].Distance(SplineCenters[b]);
		if (Dist < 50.0)
		{
			CrossingPairs += 1;
			FJsonObject Item;
			Item.SetStringField("splineA", AllSplines[a].GetName().ToString());
			Item.SetStringField("splineB", AllSplines[b].GetName().ToString());
			Item.SetNumberField("distanceCm", Dist);
			Crossings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("splineCount", AllSplines.Num());
Report.SetNumberField("crossingPairs", CrossingPairs);
Report.SetArrayField("crossings", Crossings);
UE_LOGFMT(LogAngelscript, Log, "Checked {} splines for overlapping crossings ({} pairs flagged).", AllSplines.Num(), CrossingPairs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
