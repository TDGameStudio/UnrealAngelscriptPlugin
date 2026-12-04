/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_DisconnectCleanResume.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_DisconnectCleanResume.
 * @topic Debugger
 */
int32 DBG_33_Proto_Disconnect_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 33;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_33_Proto_Disconnect_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 33;
	int32 /** @range-begin eval_expr */Out = DBG_33_Proto_Disconnect_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_DisconnectCleanResume.
 * @topic Debugger
 */
struct FDBG_33_Proto_Disconnect_Inspect
{
	int32 Counter = 33;
	FString Tag = "Proto_DisconnectCleanResume";
}
bool DBG_33_Proto_Disconnect_InspectLocal()
{
	FDBG_33_Proto_Disconnect_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 38;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_DisconnectCleanResume.
 * @topic Debugger
 */
int32 DBG_33_Proto_Disconnect_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 33;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
