/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_StepInFunction.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_StepInFunction.
 * @topic Debugger
 */
int32 DBG_13_Proto_StepInFunc_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 13;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_13_Proto_StepInFunc_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 13;
	int32 /** @range-begin eval_expr */Out = DBG_13_Proto_StepInFunc_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_StepInFunction.
 * @topic Debugger
 */
struct FDBG_13_Proto_StepInFunc_Inspect
{
	int32 Counter = 13;
	FString Tag = "Proto_StepInFunction";
}
bool DBG_13_Proto_StepInFunc_InspectLocal()
{
	FDBG_13_Proto_StepInFunc_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 18;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_StepInFunction.
 * @topic Debugger
 */
int32 DBG_13_Proto_StepInFunc_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 13;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
