/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_StepOverLoop.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_StepOverLoop.
 * @topic Debugger
 */
int32 DBG_15_Proto_StepOverLo_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 15;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_15_Proto_StepOverLo_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 15;
	int32 /** @range-begin eval_expr */Out = DBG_15_Proto_StepOverLo_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_StepOverLoop.
 * @topic Debugger
 */
struct FDBG_15_Proto_StepOverLo_Inspect
{
	int32 Counter = 15;
	FString Tag = "Proto_StepOverLoop";
}
bool DBG_15_Proto_StepOverLo_InspectLocal()
{
	FDBG_15_Proto_StepOverLo_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 20;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_StepOverLoop.
 * @topic Debugger
 */
int32 DBG_15_Proto_StepOverLo_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 15;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
