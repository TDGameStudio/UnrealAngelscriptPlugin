/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_FColorAndFLinearColor.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_FColorAndFLinearColor.
 * @topic Debugger
 */
int32 DBG_51_Vis_FColorAndFLi_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 51;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_51_Vis_FColorAndFLi_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 51;
	int32 /** @range-begin eval_expr */Out = DBG_51_Vis_FColorAndFLi_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_FColorAndFLinearColor.
 * @topic Debugger
 */
struct FDBG_51_Vis_FColorAndFLi_Inspect
{
	int32 Counter = 51;
	FString Tag = "Vis_FColorAndFLinearColor";
}
bool DBG_51_Vis_FColorAndFLi_InspectLocal()
{
	FDBG_51_Vis_FColorAndFLi_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 56;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_FColorAndFLinearColor.
 * @topic Debugger
 */
int32 DBG_51_Vis_FColorAndFLi_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 51;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
