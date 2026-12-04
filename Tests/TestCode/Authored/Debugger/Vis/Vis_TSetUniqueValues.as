/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_TSetUniqueValues.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_TSetUniqueValues.
 * @topic Debugger
 */
int32 DBG_55_Vis_TSetUniqueVa_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 55;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_55_Vis_TSetUniqueVa_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 55;
	int32 /** @range-begin eval_expr */Out = DBG_55_Vis_TSetUniqueVa_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_TSetUniqueValues.
 * @topic Debugger
 */
struct FDBG_55_Vis_TSetUniqueVa_Inspect
{
	int32 Counter = 55;
	FString Tag = "Vis_TSetUniqueValues";
}
bool DBG_55_Vis_TSetUniqueVa_InspectLocal()
{
	FDBG_55_Vis_TSetUniqueVa_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 60;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_TSetUniqueValues.
 * @topic Debugger
 */
int32 DBG_55_Vis_TSetUniqueVa_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 55;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
