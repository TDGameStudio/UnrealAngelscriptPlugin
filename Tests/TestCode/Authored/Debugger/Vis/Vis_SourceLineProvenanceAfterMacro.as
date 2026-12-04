/**
 * @version v1
 * @summary Debugger protocol and visualizer coverage for Vis_SourceLineProvenanceAfterMacro.
 * @topic Debugger
 * @topic Vis
 */
/**
 * @begin step-and-eval
 * @summary Breakpoint and expression evaluation for Vis_SourceLineProvenanceAfterMacro.
 * @topic Debugger
 */
int32 DBG_65_Vis_SourceLinePr_Helper(int32 Seed)
{
	int32 /** @breakpoint bp_helper */Acc = Seed * 2;
	Acc += 65;
	return /** @point pt_helper_ret */Acc;
}
int32 DBG_65_Vis_SourceLinePr_Entry()
{
	int32 /** @breakpoint bp_entry */Start = 65;
	int32 /** @range-begin eval_expr */Out = DBG_65_Vis_SourceLinePr_Helper(Start)/** @range-end eval_expr */;
	return Out;
}
/** @end */
/**
 * @begin variable-inspect
 * @summary Variable inspection site for Vis_SourceLineProvenanceAfterMacro.
 * @topic Debugger
 */
struct FDBG_65_Vis_SourceLinePr_Inspect
{
	int32 Counter = 65;
	FString Tag = "Vis_SourceLineProvenanceAfterMacro";
}
bool DBG_65_Vis_SourceLinePr_InspectLocal()
{
	FDBG_65_Vis_SourceLinePr_Inspect /** @breakpoint bp_inspect */Obj;
	Obj.Counter += /** @point pt_mutate */5;
	return Obj.Counter == 70;
}
/** @end */
/**
 * @begin loop-stepping
 * @summary Loop stepping breakpoint site for Vis_SourceLineProvenanceAfterMacro.
 * @topic Debugger
 */
int32 DBG_65_Vis_SourceLinePr_LoopStep()
{
	int32 Sum = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		/** @breakpoint bp_loop */Sum += I + 65;
	}
	return /** @point pt_loop_done */Sum;
}
/** @end */
