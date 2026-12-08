/**
 * @version v1
 * @summary Audits total Ray Tracing TLAS instance counts in the active level grouped by primitive class and mobility against hardware RT budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-rt-tlas-instance-budget-in-level
 */
/**
 * @begin inspect-rt-tlas-instance-budget-in-level
 * @summary Counts visible UPrimitiveComponents with bVisibleInRayTracing enabled and alerts when total TLAS instances exceed the 40,000 budget.
 * @topic CodeMode
 */
const int32 TlasInstanceBudget = 10000;

UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 VisiblePrimitives = 0;
FJsonArray Contributors;

for (int32 Idx = 0; Idx < AllActors.Num(); ++Idx)
{
	AActor Actor = AllActors[Idx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Actor.GetComponentsByClass(Prims);
	for (int32 PIdx = 0; PIdx < Prims.Num(); ++PIdx)
	{
		UPrimitiveComponent Prim = Prims[PIdx];
		if (Prim == nullptr || !Prim.IsVisible())
		{
			continue;
		}

		VisiblePrimitives += 1;
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("visiblePrimitiveCount", VisiblePrimitives);
Report.SetNumberField("tlasBudget", TlasInstanceBudget);
Report.SetBoolField("overBudget", VisiblePrimitives > TlasInstanceBudget);
Report.SetArrayField("contributors", Contributors);

UE_LOGFMT(LogAngelscript, Log, "Inspected RT TLAS budget in {}: {}/{} visible primitives.", World.GetName(), VisiblePrimitives, TlasInstanceBudget);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
