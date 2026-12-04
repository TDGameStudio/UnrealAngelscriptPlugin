/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_FTextLocalized.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_FTextLocalized.
 * @topic Debugger
 */
int32 DBG_47_Vis_FTextLocaliz_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 47;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_47_Vis_FTextLocaliz_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 47;
	int32 /** @range-begin eval_expr */Out = DBG_47_Vis_FTextLocaliz_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_FTextLocalized.
 * @topic Debugger
 */
struct FDBG_47_Vis_FTextLocaliz_Inspect
{
	int32 Counter = 47;
	FString Tag = "Vis_FTextLocalized";
}
bool DBG_47_Vis_FTextLocaliz_InspectLocal()
{
	FDBG_47_Vis_FTextLocaliz_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 52;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_FTextLocalized.
 * @topic Debugger
 */
int32 DBG_47_Vis_FTextLocaliz_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 47;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
