/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_EvaluateExpressionMember.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_EvaluateExpressionMember.
 * @topic Debugger
 */
int32 DBG_23_Proto_EvaluateEx_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 23;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_23_Proto_EvaluateEx_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 23;
	int32 /** @range-begin eval_expr */Out = DBG_23_Proto_EvaluateEx_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_EvaluateExpressionMember.
 * @topic Debugger
 */
struct FDBG_23_Proto_EvaluateEx_Inspect
{
	int32 Counter = 23;
	FString Tag = "Proto_EvaluateExpressionMember";
}
bool DBG_23_Proto_EvaluateEx_InspectLocal()
{
	FDBG_23_Proto_EvaluateEx_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 28;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_EvaluateExpressionMember.
 * @topic Debugger
 */
int32 DBG_23_Proto_EvaluateEx_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 23;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
