/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_RequestCallStack.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_RequestCallStack.
 * @topic Debugger
 */
int32 DBG_5_Proto_RequestCal_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 5;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_5_Proto_RequestCal_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 5;
	int32 /** @range-begin eval_expr */Out = DBG_5_Proto_RequestCal_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_RequestCallStack.
 * @topic Debugger
 */
struct FDBG_5_Proto_RequestCal_Inspect
{
	int32 Counter = 5;
	FString Tag = "Proto_RequestCallStack";
}
bool DBG_5_Proto_RequestCal_InspectLocal()
{
	FDBG_5_Proto_RequestCal_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 10;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_RequestCallStack.
 * @topic Debugger
 */
int32 DBG_5_Proto_RequestCal_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 5;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
