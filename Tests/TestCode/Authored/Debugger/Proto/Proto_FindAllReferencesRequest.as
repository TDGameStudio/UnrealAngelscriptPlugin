/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Proto_FindAllReferencesRequest.
 * @topic Debugger
 * @topic Proto
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Proto_FindAllReferencesRequest.
 * @topic Debugger
 */
int32 DBG_35_Proto_FindAllRef_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 35;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_35_Proto_FindAllRef_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 35;
	int32 /** @range-begin eval_expr */Out = DBG_35_Proto_FindAllRef_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Proto_FindAllReferencesRequest.
 * @topic Debugger
 */
struct FDBG_35_Proto_FindAllRef_Inspect
{
	int32 Counter = 35;
	FString Tag = "Proto_FindAllReferencesRequest";
}
bool DBG_35_Proto_FindAllRef_InspectLocal()
{
	FDBG_35_Proto_FindAllRef_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 40;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Proto_FindAllReferencesRequest.
 * @topic Debugger
 */
int32 DBG_35_Proto_FindAllRef_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 35;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
