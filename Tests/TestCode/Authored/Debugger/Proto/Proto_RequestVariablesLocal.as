/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_RequestVariablesLocal.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_RequestVariablesLocal.
 * @topic Debugger
 */
int32 DBG_18_Proto_RequestVar_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 18;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_18_Proto_RequestVar_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 18;
	int32 /** @range-begin eval_expr */Out = DBG_18_Proto_RequestVar_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_RequestVariablesLocal.
 * @topic Debugger
 */
struct FDBG_18_Proto_RequestVar_Inspect
{
	int32 Counter = 18;
	FString Tag = "Proto_RequestVariablesLocal";
}
bool DBG_18_Proto_RequestVar_InspectLocal()
{
	FDBG_18_Proto_RequestVar_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 23;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_RequestVariablesLocal.
 * @topic Debugger
 */
int32 DBG_18_Proto_RequestVar_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 18;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
