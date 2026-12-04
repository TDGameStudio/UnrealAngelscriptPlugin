/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_DataBreakpointClearAndRebind.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_DataBreakpointClearAndRebind.
 * @topic Debugger
 */
int32 DBG_41_Proto_DataBreakp_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 41;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_41_Proto_DataBreakp_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 41;
	int32 /** @range-begin eval_expr */Out = DBG_41_Proto_DataBreakp_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_DataBreakpointClearAndRebind.
 * @topic Debugger
 */
struct FDBG_41_Proto_DataBreakp_Inspect
{
	int32 Counter = 41;
	FString Tag = "Proto_DataBreakpointClearAndRebind";
}
bool DBG_41_Proto_DataBreakp_InspectLocal()
{
	FDBG_41_Proto_DataBreakp_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 46;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_DataBreakpointClearAndRebind.
 * @topic Debugger
 */
int32 DBG_41_Proto_DataBreakp_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 41;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
