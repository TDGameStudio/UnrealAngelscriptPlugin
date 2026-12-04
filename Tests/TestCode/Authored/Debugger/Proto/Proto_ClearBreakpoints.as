/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_ClearBreakpoints.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_ClearBreakpoints.
 * @topic Debugger
 */
int32 DBG_6_Proto_ClearBreak_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 6;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_6_Proto_ClearBreak_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 6;
	int32 /** @range-begin eval_expr */Out = DBG_6_Proto_ClearBreak_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_ClearBreakpoints.
 * @topic Debugger
 */
struct FDBG_6_Proto_ClearBreak_Inspect
{
	int32 Counter = 6;
	FString Tag = "Proto_ClearBreakpoints";
}
bool DBG_6_Proto_ClearBreak_InspectLocal()
{
	FDBG_6_Proto_ClearBreak_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 11;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_ClearBreakpoints.
 * @topic Debugger
 */
int32 DBG_6_Proto_ClearBreak_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 6;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
