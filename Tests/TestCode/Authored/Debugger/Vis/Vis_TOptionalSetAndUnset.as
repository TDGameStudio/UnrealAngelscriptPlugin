/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_TOptionalSetAndUnset.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_TOptionalSetAndUnset.
 * @topic Debugger
 */
int32 DBG_56_Vis_TOptionalSet_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 56;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_56_Vis_TOptionalSet_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 56;
	int32 /** @range-begin eval_expr */Out = DBG_56_Vis_TOptionalSet_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_TOptionalSetAndUnset.
 * @topic Debugger
 */
struct FDBG_56_Vis_TOptionalSet_Inspect
{
	int32 Counter = 56;
	FString Tag = "Vis_TOptionalSetAndUnset";
}
bool DBG_56_Vis_TOptionalSet_InspectLocal()
{
	FDBG_56_Vis_TOptionalSet_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 61;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_TOptionalSetAndUnset.
 * @topic Debugger
 */
int32 DBG_56_Vis_TOptionalSet_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 56;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
