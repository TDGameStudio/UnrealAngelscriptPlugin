/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_DelegateBoundTarget.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_DelegateBoundTarget.
 * @topic Debugger
 */
int32 DBG_64_Vis_DelegateBoun_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 64;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_64_Vis_DelegateBoun_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 64;
	int32 /** @range-begin eval_expr */Out = DBG_64_Vis_DelegateBoun_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_DelegateBoundTarget.
 * @topic Debugger
 */
struct FDBG_64_Vis_DelegateBoun_Inspect
{
	int32 Counter = 64;
	FString Tag = "Vis_DelegateBoundTarget";
}
bool DBG_64_Vis_DelegateBoun_InspectLocal()
{
	FDBG_64_Vis_DelegateBoun_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 69;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_DelegateBoundTarget.
 * @topic Debugger
 */
int32 DBG_64_Vis_DelegateBoun_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 64;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
