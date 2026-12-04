/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_ExceptionBreakNullHandle.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_ExceptionBreakNullHandle.
 * @topic Debugger
 */
int32 DBG_30_Proto_ExceptionB_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 30;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_30_Proto_ExceptionB_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 30;
	int32 /** @range-begin eval_expr */Out = DBG_30_Proto_ExceptionB_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_ExceptionBreakNullHandle.
 * @topic Debugger
 */
struct FDBG_30_Proto_ExceptionB_Inspect
{
	int32 Counter = 30;
	FString Tag = "Proto_ExceptionBreakNullHandle";
}
bool DBG_30_Proto_ExceptionB_InspectLocal()
{
	FDBG_30_Proto_ExceptionB_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 35;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_ExceptionBreakNullHandle.
 * @topic Debugger
 */
int32 DBG_30_Proto_ExceptionB_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 30;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
