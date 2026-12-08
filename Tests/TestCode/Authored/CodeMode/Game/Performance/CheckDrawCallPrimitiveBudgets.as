/**
 * @version v1
 * @summary Audit runtime draw call and primitive counts from frame timings against scene budgets and correlate with visible primitives.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeDeepDebug
 *
 * check-draw-call-primitive-budgets
 */
/**
 * @begin check-draw-call-primitive-budgets
 * @summary Compares PerfDebug::GetFrameTimings DrawCalls and PrimitivesDrawn against budgets alongside visible UPrimitiveComponent counts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for draw call and primitive budget audit.");
}

auto Timings = PerfDebug::GetFrameTimings();
int32 DrawCallBudget = 2500;
int32 PrimitiveBudget = 2000000;

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 VisiblePrimitives = 0;
int32 HighMaterialSlotPrimitives = 0;
for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Actor.GetComponentsByClass(Prims);
	for (int32 PrimIdx = 0; PrimIdx < Prims.Num(); ++PrimIdx)
	{
		UPrimitiveComponent Prim = Prims[PrimIdx];
		if (Prim == nullptr || !Prim.IsVisible())
		{
			continue;
		}
		VisiblePrimitives += 1;
		if (Prim.GetNumMaterials() >= 6)
		{
			HighMaterialSlotPrimitives += 1;
		}
	}
}

bool bDrawCallOverBudget = Timings.DrawCalls > DrawCallBudget;
bool bPrimitiveOverBudget = Timings.PrimitivesDrawn > PrimitiveBudget;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("drawCalls", Timings.DrawCalls);
Report.SetNumberField("drawCallBudget", DrawCallBudget);
Report.SetBoolField("drawCallsOverBudget", bDrawCallOverBudget);
Report.SetNumberField("primitivesDrawn", Timings.PrimitivesDrawn);
Report.SetNumberField("primitiveBudget", PrimitiveBudget);
Report.SetBoolField("primitivesOverBudget", bPrimitiveOverBudget);
Report.SetNumberField("visiblePrimitiveComponents", VisiblePrimitives);
Report.SetNumberField("highMaterialSlotPrimitives", HighMaterialSlotPrimitives);

UE_LOGFMT(LogAngelscript, Log, "Render budget audit: {} draw calls, {} primitives, {} visible UPrimitiveComponents.", Timings.DrawCalls, Timings.PrimitivesDrawn, VisiblePrimitives);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
