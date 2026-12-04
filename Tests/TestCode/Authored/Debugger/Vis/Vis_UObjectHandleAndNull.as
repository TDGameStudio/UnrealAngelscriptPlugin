/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_UObjectHandleAndNull.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_UObjectHandleAndNull.
 * @topic Debugger
 */
int32 DBG_57_Vis_UObjectHandl_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 57;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_57_Vis_UObjectHandl_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 57;
	int32 /** @range-begin eval_expr */Out = DBG_57_Vis_UObjectHandl_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_UObjectHandleAndNull.
 * @topic Debugger
 */
struct FDBG_57_Vis_UObjectHandl_Inspect
{
	int32 Counter = 57;
	FString Tag = "Vis_UObjectHandleAndNull";
}
bool DBG_57_Vis_UObjectHandl_InspectLocal()
{
	FDBG_57_Vis_UObjectHandl_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 62;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_UObjectHandleAndNull.
 * @topic Debugger
 */
int32 DBG_57_Vis_UObjectHandl_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 57;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
