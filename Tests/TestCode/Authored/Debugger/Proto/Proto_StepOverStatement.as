/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_StepOverStatement.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_StepOverStatement.
 * @topic Debugger
 */
int32 DBG_12_Proto_StepOverSt_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 12;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_12_Proto_StepOverSt_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 12;
	int32 /** @range-begin eval_expr */Out = DBG_12_Proto_StepOverSt_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_StepOverStatement.
 * @topic Debugger
 */
struct FDBG_12_Proto_StepOverSt_Inspect
{
	int32 Counter = 12;
	FString Tag = "Proto_StepOverStatement";
}
bool DBG_12_Proto_StepOverSt_InspectLocal()
{
	FDBG_12_Proto_StepOverSt_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 17;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_StepOverStatement.
 * @topic Debugger
 */
int32 DBG_12_Proto_StepOverSt_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 12;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
