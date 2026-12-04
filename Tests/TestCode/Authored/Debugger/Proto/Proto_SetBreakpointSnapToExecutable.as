/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_SetBreakpointSnapToExecutable.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_SetBreakpointSnapToExecutable.
 * @topic Debugger
 */
int32 DBG_9_Proto_SetBreakpo_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 9;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_9_Proto_SetBreakpo_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 9;
	int32 /** @range-begin eval_expr */Out = DBG_9_Proto_SetBreakpo_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_SetBreakpointSnapToExecutable.
 * @topic Debugger
 */
struct FDBG_9_Proto_SetBreakpo_Inspect
{
	int32 Counter = 9;
	FString Tag = "Proto_SetBreakpointSnapToExecutable";
}
bool DBG_9_Proto_SetBreakpo_InspectLocal()
{
	FDBG_9_Proto_SetBreakpo_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 14;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_SetBreakpointSnapToExecutable.
 * @topic Debugger
 */
int32 DBG_9_Proto_SetBreakpo_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 9;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
