/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_TArrayStructs.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_TArrayStructs.
 * @topic Debugger
 */
int32 DBG_53_Vis_TArrayStruct_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 53;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_53_Vis_TArrayStruct_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 53;
	int32 /** @range-begin eval_expr */Out = DBG_53_Vis_TArrayStruct_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_TArrayStructs.
 * @topic Debugger
 */
struct FDBG_53_Vis_TArrayStruct_Inspect
{
	int32 Counter = 53;
	FString Tag = "Vis_TArrayStructs";
}
bool DBG_53_Vis_TArrayStruct_InspectLocal()
{
	FDBG_53_Vis_TArrayStruct_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 58;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_TArrayStructs.
 * @topic Debugger
 */
int32 DBG_53_Vis_TArrayStruct_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 53;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
