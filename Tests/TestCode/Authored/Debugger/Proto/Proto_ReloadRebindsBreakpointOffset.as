/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_ReloadRebindsBreakpointOffset.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_ReloadRebindsBreakpointOffset.
 * @topic Debugger
 */
int32 DBG_44_Proto_ReloadRebi_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 44;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_44_Proto_ReloadRebi_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 44;
	int32 /** @range-begin eval_expr */Out = DBG_44_Proto_ReloadRebi_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_ReloadRebindsBreakpointOffset.
 * @topic Debugger
 */
struct FDBG_44_Proto_ReloadRebi_Inspect
{
	int32 Counter = 44;
	FString Tag = "Proto_ReloadRebindsBreakpointOffset";
}
bool DBG_44_Proto_ReloadRebi_InspectLocal()
{
	FDBG_44_Proto_ReloadRebi_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 49;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_ReloadRebindsBreakpointOffset.
 * @topic Debugger
 */
int32 DBG_44_Proto_ReloadRebi_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 44;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
