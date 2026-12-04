/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_FRotatorAndFQuat.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_FRotatorAndFQuat.
 * @topic Debugger
 */
int32 DBG_49_Vis_FRotatorAndF_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 49;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_49_Vis_FRotatorAndF_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 49;
	int32 /** @range-begin eval_expr */Out = DBG_49_Vis_FRotatorAndF_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_FRotatorAndFQuat.
 * @topic Debugger
 */
struct FDBG_49_Vis_FRotatorAndF_Inspect
{
	int32 Counter = 49;
	FString Tag = "Vis_FRotatorAndFQuat";
}
bool DBG_49_Vis_FRotatorAndF_InspectLocal()
{
	FDBG_49_Vis_FRotatorAndF_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 54;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_FRotatorAndFQuat.
 * @topic Debugger
 */
int32 DBG_49_Vis_FRotatorAndF_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 49;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
