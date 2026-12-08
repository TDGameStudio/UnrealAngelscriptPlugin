/**
 * @version v1
 * @summary Audit CommonUI activatable widget blueprints for activation focus support, back-handler flags, and input configuration consistency.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-common-ui-activatable-widget-input-confi
 */
/**
 * @begin check-common-ui-activatable-widget-input-confi
 * @summary Inspects UCommonActivatableWidget CDOs and Blueprints to verify activation focus flags and back-action handling consistency.
 * @topic CodeMode
 */
TArray<UObject> ActivatableCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UCommonActivatableWidget::StaticClass(), ActivatableCDOs);

FJsonObject Report;
FJsonArray FocusConfigIssues;
int32 BackHandlerCount = 0;
int32 AutoActivateCount = 0;

for (int32 Idx = 0; Idx < ActivatableCDOs.Num(); ++Idx)
{
	UCommonActivatableWidget Activatable = Cast<UCommonActivatableWidget>(ActivatableCDOs[Idx]);
	if (Activatable == nullptr)
	{
		continue;
	}

	if (Activatable.bIsBackHandler)
	{
		BackHandlerCount += 1;
	}
	if (Activatable.bAutoActivate)
	{
		AutoActivateCount += 1;
	}

	bool bMissingFocusTarget = Activatable.bSupportsActivationFocus && !UMGAudit::OverridesGetDesiredFocusTarget(Activatable.GetClass());
	bool bBackActionWithoutHandler = Activatable.bIsBackActionDisplayedInActionBar && !Activatable.bIsBackHandler;

	if (bMissingFocusTarget || bBackActionWithoutHandler)
	{
		FJsonObject Issue;
		Issue.SetStringField("widgetClass", Activatable.GetClass().GetName());
		Issue.SetStringField("path", Activatable.GetPathName());
		Issue.SetBoolField("missingDesiredFocusTargetOverride", bMissingFocusTarget);
		Issue.SetBoolField("backActionWithoutBackHandler", bBackActionWithoutHandler);
		FocusConfigIssues.AddObject(Issue);
	}
}

Report.SetNumberField("totalActivatableWidgets", ActivatableCDOs.Num());
Report.SetNumberField("backHandlerCount", BackHandlerCount);
Report.SetNumberField("autoActivateCount", AutoActivateCount);
Report.SetNumberField("configIssueCount", FocusConfigIssues.Num());
Report.SetArrayField("configIssues", FocusConfigIssues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} UCommonActivatableWidget CDOs ({} focus/back-handler configuration issues).", ActivatableCDOs.Num(), FocusConfigIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
