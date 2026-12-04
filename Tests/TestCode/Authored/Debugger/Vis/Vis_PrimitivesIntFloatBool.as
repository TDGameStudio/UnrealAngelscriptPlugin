/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_PrimitivesIntFloatBool.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_PrimitivesIntFloatBool.
 * @topic Debugger
 */
int32 DBG_45_Vis_PrimitivesIn_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 45;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_45_Vis_PrimitivesIn_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 45;
	int32 /** @range-begin eval_expr */Out = DBG_45_Vis_PrimitivesIn_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_PrimitivesIntFloatBool.
 * @topic Debugger
 */
struct FDBG_45_Vis_PrimitivesIn_Inspect
{
	int32 Counter = 45;
	FString Tag = "Vis_PrimitivesIntFloatBool";
}
bool DBG_45_Vis_PrimitivesIn_InspectLocal()
{
	FDBG_45_Vis_PrimitivesIn_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 50;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_PrimitivesIntFloatBool.
 * @topic Debugger
 */
int32 DBG_45_Vis_PrimitivesIn_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 45;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
