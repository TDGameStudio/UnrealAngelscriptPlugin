/**
 * @version v1
 * @summary Cycles the active editor viewport through diagnostic view modes and restores the original EViewModeIndex after verifying transitions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * toggle-viewport-view-mode-check-pass
 */
/**
 * @begin toggle-viewport-view-mode-check-pass
 * @summary Transitions FLevelEditorViewportClient through Lit, Unlit, ShaderComplexity, QuadOverdraw, and CollisionPawn view modes and restores the starting mode.
 * @topic CodeMode
 */
FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client available for view-mode audit.");
}

EViewModeIndex InitialMode = ActiveViewport.GetViewMode();
TArray<EViewModeIndex> AuditModes;
AuditModes.Add(EViewModeIndex::VMI_Lit);
AuditModes.Add(EViewModeIndex::VMI_Unlit);
AuditModes.Add(EViewModeIndex::VMI_ShaderComplexity);
AuditModes.Add(EViewModeIndex::VMI_QuadOverdraw);
AuditModes.Add(EViewModeIndex::VMI_CollisionPawn);

FJsonArray Transitions;
int32 VerifiedCount = 0;

for (int32 Index = 0; Index < AuditModes.Num(); ++Index)
{
	EViewModeIndex TargetMode = AuditModes[Index];
	ActiveViewport.SetViewMode(TargetMode);
	ActiveViewport.Invalidate();

	EViewModeIndex AppliedMode = ActiveViewport.GetViewMode();
	bool bMatched = AppliedMode == TargetMode;
	if (bMatched)
	{
		VerifiedCount += 1;
	}

	FJsonObject Step;
	Step.SetNumberField("requestedMode", int32(TargetMode));
	Step.SetNumberField("appliedMode", int32(AppliedMode));
	Step.SetBoolField("verified", bMatched);
	Transitions.AddObject(Step);
}

ActiveViewport.SetViewMode(InitialMode);
ActiveViewport.Invalidate();

FJsonObject Report;
Report.SetNumberField("initialViewMode", int32(InitialMode));
Report.SetNumberField("modesTested", AuditModes.Num());
Report.SetNumberField("modesVerified", VerifiedCount);
Report.SetBoolField("restoredInitialMode", ActiveViewport.GetViewMode() == InitialMode);
Report.SetArrayField("transitions", Transitions);

UE_LOGFMT(LogAngelscript, Log, "Verified {}/{} viewport view-mode transitions and restored initial mode.", VerifiedCount, AuditModes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
