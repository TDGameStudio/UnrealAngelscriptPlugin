/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_StepOutFunction.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_StepOutFunction.
 * @topic Debugger
 */
int32 DBG_14_Proto_StepOutFun_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 14;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_14_Proto_StepOutFun_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 14;
	int32 /** @range-begin eval_expr */Out = DBG_14_Proto_StepOutFun_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_StepOutFunction.
 * @topic Debugger
 */
struct FDBG_14_Proto_StepOutFun_Inspect
{
	int32 Counter = 14;
	FString Tag = "Proto_StepOutFunction";
}
bool DBG_14_Proto_StepOutFun_InspectLocal()
{
	FDBG_14_Proto_StepOutFun_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 19;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_StepOutFunction.
 * @topic Debugger
 */
int32 DBG_14_Proto_StepOutFun_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 14;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
