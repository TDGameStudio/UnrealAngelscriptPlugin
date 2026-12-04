/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_FTransformMatrix.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_FTransformMatrix.
 * @topic Debugger
 */
int32 DBG_50_Vis_FTransformMa_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 50;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_50_Vis_FTransformMa_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 50;
	int32 /** @range-begin eval_expr */Out = DBG_50_Vis_FTransformMa_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_FTransformMatrix.
 * @topic Debugger
 */
struct FDBG_50_Vis_FTransformMa_Inspect
{
	int32 Counter = 50;
	FString Tag = "Vis_FTransformMatrix";
}
bool DBG_50_Vis_FTransformMa_InspectLocal()
{
	FDBG_50_Vis_FTransformMa_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 55;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_FTransformMatrix.
 * @topic Debugger
 */
int32 DBG_50_Vis_FTransformMa_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 50;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
