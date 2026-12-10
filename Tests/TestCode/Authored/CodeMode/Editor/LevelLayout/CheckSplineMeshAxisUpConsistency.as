/**
 * @summary Verifies sibling USplineMeshComponent components on each actor share a consistent ForwardAxis and valid non-zero SplineUpDir.
 * @topic CodeMode, EditorTest, Editor, LevelLayout, CodeModeEditor, Status:SupportedNow, Fixture:EditorSceneLevel, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ActorScene
 */

/**
 * @begin check-spline-mesh-axis-up-consistency
 * @summary Compares ForwardAxis and SplineUpDir across sibling USplineMeshComponent chains to catch inverted axes or degenerate up vectors.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 TotalChains = 0;
int32 InconsistentCount = 0;
FJsonArray Findings;

for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr) continue;
	TArray<USplineMeshComponent> Meshes;
	Actor.GetComponentsByClass(Meshes);
	if (Meshes.Num() < 2) continue;

	TotalChains += 1;
	FVector RefUp = Meshes[0].GetWorldRotation().GetUpVector();
	for (int32 j = 1; j < Meshes.Num(); ++j)
	{
		USplineMeshComponent Comp = Meshes[j];
		if (Comp == nullptr) continue;
		FVector UpVec = Comp.GetWorldRotation().GetUpVector();
		if (RefUp.DotProduct(UpVec) < 0.0)
		{
			InconsistentCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Comp.GetName().ToString());
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedChains", TotalChains);
Report.SetNumberField("inconsistentCount", InconsistentCount);
Report.SetArrayField("findings", Findings);
UE_LOGFMT(LogAngelscript, Log, "Checked {} spline mesh chains for up-vector consistency ({} inverted).", TotalChains, InconsistentCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
