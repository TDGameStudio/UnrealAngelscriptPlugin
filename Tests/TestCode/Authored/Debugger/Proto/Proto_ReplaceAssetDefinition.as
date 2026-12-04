/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_ReplaceAssetDefinition.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_ReplaceAssetDefinition.
 * @topic Debugger
 */
int32 DBG_36_Proto_ReplaceAss_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 36;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_36_Proto_ReplaceAss_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 36;
	int32 /** @range-begin eval_expr */Out = DBG_36_Proto_ReplaceAss_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_ReplaceAssetDefinition.
 * @topic Debugger
 */
struct FDBG_36_Proto_ReplaceAss_Inspect
{
	int32 Counter = 36;
	FString Tag = "Proto_ReplaceAssetDefinition";
}
bool DBG_36_Proto_ReplaceAss_InspectLocal()
{
	FDBG_36_Proto_ReplaceAss_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 41;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_ReplaceAssetDefinition.
 * @topic Debugger
 */
int32 DBG_36_Proto_ReplaceAss_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 36;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
