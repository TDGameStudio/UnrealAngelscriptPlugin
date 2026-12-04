/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_TWeakObjectPtrValidAndStale.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_TWeakObjectPtrValidAndStale.
 * @topic Debugger
 */
int32 DBG_58_Vis_TWeakObjectP_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 58;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_58_Vis_TWeakObjectP_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 58;
	int32 /** @range-begin eval_expr */Out = DBG_58_Vis_TWeakObjectP_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_TWeakObjectPtrValidAndStale.
 * @topic Debugger
 */
struct FDBG_58_Vis_TWeakObjectP_Inspect
{
	int32 Counter = 58;
	FString Tag = "Vis_TWeakObjectPtrValidAndStale";
}
bool DBG_58_Vis_TWeakObjectP_InspectLocal()
{
	FDBG_58_Vis_TWeakObjectP_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 63;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_TWeakObjectPtrValidAndStale.
 * @topic Debugger
 */
int32 DBG_58_Vis_TWeakObjectP_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 58;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
