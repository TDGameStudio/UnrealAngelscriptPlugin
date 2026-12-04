/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_NestedStructMembers.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_NestedStructMembers.
 * @topic Debugger
 */
int32 DBG_62_Vis_NestedStruct_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 62;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_62_Vis_NestedStruct_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 62;
	int32 /** @range-begin eval_expr */Out = DBG_62_Vis_NestedStruct_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_NestedStructMembers.
 * @topic Debugger
 */
struct FDBG_62_Vis_NestedStruct_Inspect
{
	int32 Counter = 62;
	FString Tag = "Vis_NestedStructMembers";
}
bool DBG_62_Vis_NestedStruct_InspectLocal()
{
	FDBG_62_Vis_NestedStruct_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 67;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_NestedStructMembers.
 * @topic Debugger
 */
int32 DBG_62_Vis_NestedStruct_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 62;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
