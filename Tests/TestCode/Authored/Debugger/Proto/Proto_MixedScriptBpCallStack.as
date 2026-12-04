/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_MixedScriptBpCallStack.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_MixedScriptBpCallStack.
 * @topic Debugger
 */
int32 DBG_43_Proto_MixedScrip_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 43;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_43_Proto_MixedScrip_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 43;
	int32 /** @range-begin eval_expr */Out = DBG_43_Proto_MixedScrip_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_MixedScriptBpCallStack.
 * @topic Debugger
 */
struct FDBG_43_Proto_MixedScrip_Inspect
{
	int32 Counter = 43;
	FString Tag = "Proto_MixedScriptBpCallStack";
}
bool DBG_43_Proto_MixedScrip_InspectLocal()
{
	FDBG_43_Proto_MixedScrip_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 48;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_MixedScriptBpCallStack.
 * @topic Debugger
 */
int32 DBG_43_Proto_MixedScrip_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 43;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
