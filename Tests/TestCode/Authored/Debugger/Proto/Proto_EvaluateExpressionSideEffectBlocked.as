/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_EvaluateExpressionSideEffectBlocked.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_EvaluateExpressionSideEffectBlocked.
 * @topic Debugger
 */
int32 DBG_25_Proto_EvaluateEx_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 25;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_25_Proto_EvaluateEx_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 25;
	int32 /** @range-begin eval_expr */Out = DBG_25_Proto_EvaluateEx_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_EvaluateExpressionSideEffectBlocked.
 * @topic Debugger
 */
struct FDBG_25_Proto_EvaluateEx_Inspect
{
	int32 Counter = 25;
	FString Tag = "Proto_EvaluateExpressionSideEffectBlocked";
}
bool DBG_25_Proto_EvaluateEx_InspectLocal()
{
	FDBG_25_Proto_EvaluateEx_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 30;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_EvaluateExpressionSideEffectBlocked.
 * @topic Debugger
 */
int32 DBG_25_Proto_EvaluateEx_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 25;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
