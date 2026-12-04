/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_ExceptionBreakOnThrow.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_ExceptionBreakOnThrow.
 * @topic Debugger
 */
int32 DBG_29_Proto_ExceptionB_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 29;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_29_Proto_ExceptionB_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 29;
	int32 /** @range-begin eval_expr */Out = DBG_29_Proto_ExceptionB_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_ExceptionBreakOnThrow.
 * @topic Debugger
 */
struct FDBG_29_Proto_ExceptionB_Inspect
{
	int32 Counter = 29;
	FString Tag = "Proto_ExceptionBreakOnThrow";
}
bool DBG_29_Proto_ExceptionB_InspectLocal()
{
	FDBG_29_Proto_ExceptionB_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 34;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_ExceptionBreakOnThrow.
 * @topic Debugger
 */
int32 DBG_29_Proto_ExceptionB_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 29;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
