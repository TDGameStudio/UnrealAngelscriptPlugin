/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_FStringAndFName.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_FStringAndFName.
 * @topic Debugger
 */
int32 DBG_46_Vis_FStringAndFN_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 46;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_46_Vis_FStringAndFN_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 46;
	int32 /** @range-begin eval_expr */Out = DBG_46_Vis_FStringAndFN_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_FStringAndFName.
 * @topic Debugger
 */
struct FDBG_46_Vis_FStringAndFN_Inspect
{
	int32 Counter = 46;
	FString Tag = "Vis_FStringAndFName";
}
bool DBG_46_Vis_FStringAndFN_InspectLocal()
{
	FDBG_46_Vis_FStringAndFN_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 51;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_FStringAndFName.
 * @topic Debugger
 */
int32 DBG_46_Vis_FStringAndFN_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 46;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
