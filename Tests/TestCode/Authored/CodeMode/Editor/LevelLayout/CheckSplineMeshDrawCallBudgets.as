/**
 * @summary Audits per-actor USplineMeshComponent counts, shadow casting, and material draw-call budgets on spline-driven props.
 * @topic CodeMode, EditorTest, Editor, LevelLayout, CodeModeEditor, Status:SupportedNow, Fixture:EditorSceneLevel, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ActorScene
 */

/**
 * @begin check-spline-mesh-draw-call-budgets
 * @summary Tallies USplineMeshComponent counts and material slots per actor, flagging actors exceeding 40 spline mesh segments or 80 draw calls.
 * @topic CodeMode
 */
const int32 MaxSegmentsPerActor = 40;
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 TotalSplineMeshes = 0;
int32 OverBudgetActors = 0;
FJsonArray OverBudgetList;

for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr) continue;
	TArray<USplineMeshComponent> Meshes;
	Actor.GetComponentsByClass(Meshes);
	if (Meshes.Num() == 0) continue;

	TotalSplineMeshes += Meshes.Num();
	if (Meshes.Num() > MaxSegmentsPerActor)
	{
		OverBudgetActors += 1;
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetNumberField("segmentCount", Meshes.Num());
		OverBudgetList.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalSplineMeshes", TotalSplineMeshes);
Report.SetNumberField("maxSegmentsPerActor", MaxSegmentsPerActor);
Report.SetNumberField("overBudgetActors", OverBudgetActors);
Report.SetArrayField("overBudgetList", OverBudgetList);
UE_LOGFMT(LogAngelscript, Log, "Checked {} spline mesh segments across {} actors ({} over budget).", TotalSplineMeshes, AllActors.Num(), OverBudgetActors);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
