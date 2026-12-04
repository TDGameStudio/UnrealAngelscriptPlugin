/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_TSoftObjectPtrPath.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_TSoftObjectPtrPath.
 * @topic Debugger
 */
int32 DBG_59_Vis_TSoftObjectP_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 59;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_59_Vis_TSoftObjectP_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 59;
	int32 /** @range-begin eval_expr */Out = DBG_59_Vis_TSoftObjectP_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_TSoftObjectPtrPath.
 * @topic Debugger
 */
struct FDBG_59_Vis_TSoftObjectP_Inspect
{
	int32 Counter = 59;
	FString Tag = "Vis_TSoftObjectPtrPath";
}
bool DBG_59_Vis_TSoftObjectP_InspectLocal()
{
	FDBG_59_Vis_TSoftObjectP_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 64;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_TSoftObjectPtrPath.
 * @topic Debugger
 */
int32 DBG_59_Vis_TSoftObjectP_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 59;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
