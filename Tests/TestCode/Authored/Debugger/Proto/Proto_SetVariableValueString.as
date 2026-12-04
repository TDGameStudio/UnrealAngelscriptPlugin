/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_SetVariableValueString.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_SetVariableValueString.
 * @topic Debugger
 */
int32 DBG_28_Proto_SetVariabl_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 28;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_28_Proto_SetVariabl_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 28;
	int32 /** @range-begin eval_expr */Out = DBG_28_Proto_SetVariabl_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_SetVariableValueString.
 * @topic Debugger
 */
struct FDBG_28_Proto_SetVariabl_Inspect
{
	int32 Counter = 28;
	FString Tag = "Proto_SetVariableValueString";
}
bool DBG_28_Proto_SetVariabl_InspectLocal()
{
	FDBG_28_Proto_SetVariabl_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 33;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_SetVariableValueString.
 * @topic Debugger
 */
int32 DBG_28_Proto_SetVariabl_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 28;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
