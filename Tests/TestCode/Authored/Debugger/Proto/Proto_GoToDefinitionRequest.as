/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_GoToDefinitionRequest.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_GoToDefinitionRequest.
 * @topic Debugger
 */
int32 DBG_34_Proto_GoToDefini_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 34;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_34_Proto_GoToDefini_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 34;
	int32 /** @range-begin eval_expr */Out = DBG_34_Proto_GoToDefini_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_GoToDefinitionRequest.
 * @topic Debugger
 */
struct FDBG_34_Proto_GoToDefini_Inspect
{
	int32 Counter = 34;
	FString Tag = "Proto_GoToDefinitionRequest";
}
bool DBG_34_Proto_GoToDefini_InspectLocal()
{
	FDBG_34_Proto_GoToDefini_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 39;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_GoToDefinitionRequest.
 * @topic Debugger
 */
int32 DBG_34_Proto_GoToDefini_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 34;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
