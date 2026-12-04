/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_TSubclassOfClass.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_TSubclassOfClass.
 * @topic Debugger
 */
int32 DBG_60_Vis_TSubclassOfC_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 60;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_60_Vis_TSubclassOfC_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 60;
	int32 /** @range-begin eval_expr */Out = DBG_60_Vis_TSubclassOfC_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_TSubclassOfClass.
 * @topic Debugger
 */
struct FDBG_60_Vis_TSubclassOfC_Inspect
{
	int32 Counter = 60;
	FString Tag = "Vis_TSubclassOfClass";
}
bool DBG_60_Vis_TSubclassOfC_InspectLocal()
{
	FDBG_60_Vis_TSubclassOfC_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 65;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_TSubclassOfClass.
 * @topic Debugger
 */
int32 DBG_60_Vis_TSubclassOfC_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 60;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
