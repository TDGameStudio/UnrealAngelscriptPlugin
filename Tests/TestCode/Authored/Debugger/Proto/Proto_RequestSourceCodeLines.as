/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_RequestSourceCodeLines.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_RequestSourceCodeLines.
 * @topic Debugger
 */
int32 DBG_32_Proto_RequestSou_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 32;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_32_Proto_RequestSou_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 32;
	int32 /** @range-begin eval_expr */Out = DBG_32_Proto_RequestSou_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_RequestSourceCodeLines.
 * @topic Debugger
 */
struct FDBG_32_Proto_RequestSou_Inspect
{
	int32 Counter = 32;
	FString Tag = "Proto_RequestSourceCodeLines";
}
bool DBG_32_Proto_RequestSou_InspectLocal()
{
	FDBG_32_Proto_RequestSou_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 37;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_RequestSourceCodeLines.
 * @topic Debugger
 */
int32 DBG_32_Proto_RequestSou_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 32;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
