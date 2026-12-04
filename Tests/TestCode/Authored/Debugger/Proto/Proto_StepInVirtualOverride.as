/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_StepInVirtualOverride.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_StepInVirtualOverride.
 * @topic Debugger
 */
int32 DBG_16_Proto_StepInVirt_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 16;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_16_Proto_StepInVirt_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 16;
	int32 /** @range-begin eval_expr */Out = DBG_16_Proto_StepInVirt_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_StepInVirtualOverride.
 * @topic Debugger
 */
struct FDBG_16_Proto_StepInVirt_Inspect
{
	int32 Counter = 16;
	FString Tag = "Proto_StepInVirtualOverride";
}
bool DBG_16_Proto_StepInVirt_InspectLocal()
{
	FDBG_16_Proto_StepInVirt_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 21;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_StepInVirtualOverride.
 * @topic Debugger
 */
int32 DBG_16_Proto_StepInVirt_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 16;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
