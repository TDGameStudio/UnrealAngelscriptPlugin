/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_FVectorAndFVector2D.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_FVectorAndFVector2D.
 * @topic Debugger
 */
int32 DBG_48_Vis_FVectorAndFV_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 48;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_48_Vis_FVectorAndFV_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 48;
	int32 /** @range-begin eval_expr */Out = DBG_48_Vis_FVectorAndFV_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_FVectorAndFVector2D.
 * @topic Debugger
 */
struct FDBG_48_Vis_FVectorAndFV_Inspect
{
	int32 Counter = 48;
	FString Tag = "Vis_FVectorAndFVector2D";
}
bool DBG_48_Vis_FVectorAndFV_InspectLocal()
{
	FDBG_48_Vis_FVectorAndFV_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 53;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_FVectorAndFVector2D.
 * @topic Debugger
 */
int32 DBG_48_Vis_FVectorAndFV_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 48;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
