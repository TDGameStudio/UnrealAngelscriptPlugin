/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_PauseExecution.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_PauseExecution.
 * @topic Debugger
 */
int32 DBG_3_Proto_PauseExecu_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 3;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_3_Proto_PauseExecu_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 3;
	int32 /** @range-begin eval_expr */Out = DBG_3_Proto_PauseExecu_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_PauseExecution.
 * @topic Debugger
 */
struct FDBG_3_Proto_PauseExecu_Inspect
{
	int32 Counter = 3;
	FString Tag = "Proto_PauseExecution";
}
bool DBG_3_Proto_PauseExecu_InspectLocal()
{
	FDBG_3_Proto_PauseExecu_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 8;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_PauseExecution.
 * @topic Debugger
 */
int32 DBG_3_Proto_PauseExecu_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 3;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
