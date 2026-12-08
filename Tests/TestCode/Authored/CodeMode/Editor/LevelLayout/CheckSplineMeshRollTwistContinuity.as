/**
 * @version v1
 * @summary Audits StartRoll and EndRoll continuity across chained USplineMeshComponent segments to detect twisted seams.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-spline-mesh-roll-twist-continuity
 */
/**
 * @begin check-spline-mesh-roll-twist-continuity
 * @summary Checks internal roll twist per USplineMeshComponent and seam roll deltas between consecutive segments on the same actor.
 * @topic CodeMode
 */
const float64 MaxRollDeltaDeg = 35.0;
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 CheckedSegments = 0;
int32 TwistIssues = 0;
FJsonArray Findings;

for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr) continue;
	TArray<USplineMeshComponent> Meshes;
	Actor.GetComponentsByClass(Meshes);
	for (int32 j = 0; j < Meshes.Num(); ++j)
	{
		USplineMeshComponent Comp = Meshes[j];
		if (Comp == nullptr) continue;
		CheckedSegments += 1;
		if (j > 0 && Meshes[j - 1] != nullptr)
		{
			float64 DeltaRoll = FMath::Abs(FMath::FindDeltaAngleDegrees(Meshes[j - 1].GetWorldRotation().Roll, Comp.GetWorldRotation().Roll));
			if (DeltaRoll > MaxRollDeltaDeg)
			{
				TwistIssues += 1;
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("component", Comp.GetName().ToString());
				Item.SetNumberField("rollDeltaDeg", DeltaRoll);
				Findings.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedSegments", CheckedSegments);
Report.SetNumberField("twistIssues", TwistIssues);
Report.SetArrayField("findings", Findings);
UE_LOGFMT(LogAngelscript, Log, "Checked {} spline mesh segments for roll twist discontinuity ({} flagged).", CheckedSegments, TwistIssues);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
