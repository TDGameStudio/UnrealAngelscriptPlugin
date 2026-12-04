/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_DataBreakpoint1ByteBool.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_DataBreakpoint1ByteBool.
 * @topic Debugger
 */
int32 DBG_37_Proto_DataBreakp_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 37;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_37_Proto_DataBreakp_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 37;
	int32 /** @range-begin eval_expr */Out = DBG_37_Proto_DataBreakp_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_DataBreakpoint1ByteBool.
 * @topic Debugger
 */
struct FDBG_37_Proto_DataBreakp_Inspect
{
	int32 Counter = 37;
	FString Tag = "Proto_DataBreakpoint1ByteBool";
}
bool DBG_37_Proto_DataBreakp_InspectLocal()
{
	FDBG_37_Proto_DataBreakp_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 42;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_DataBreakpoint1ByteBool.
 * @topic Debugger
 */
int32 DBG_37_Proto_DataBreakp_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 37;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
