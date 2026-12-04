/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_ContinueExecution.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_ContinueExecution.
 * @topic Debugger
 */
int32 DBG_4_Proto_ContinueEx_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 4;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_4_Proto_ContinueEx_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 4;
	int32 /** @range-begin eval_expr */Out = DBG_4_Proto_ContinueEx_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_ContinueExecution.
 * @topic Debugger
 */
struct FDBG_4_Proto_ContinueEx_Inspect
{
	int32 Counter = 4;
	FString Tag = "Proto_ContinueExecution";
}
bool DBG_4_Proto_ContinueEx_InspectLocal()
{
	FDBG_4_Proto_ContinueEx_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 9;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_ContinueExecution.
 * @topic Debugger
 */
int32 DBG_4_Proto_ContinueEx_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 4;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
