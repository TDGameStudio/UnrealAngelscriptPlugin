/**
 * @version v1
 * @summary Audits active UI input mode and Slate keyboard/gamepad focus restoration after dialogue widgets close.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-dialogue-ui-focus-handback
 */
/**
 * @begin verify-dialogue-ui-focus-handback
 * @summary Inspects FSlateApplication focus targets and UGameViewportClient mouse capture mode to catch UIOnly traps or collapsed widgets holding focus.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dialogue UI focus handback audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

int32 AuditedControllers = 0;
FJsonArray FocusTraps;

for (int32 i = 0; i < Controllers.Num(); ++i)
{
	APlayerController PC = Controllers[i];
	if (PC == nullptr)
	{
		continue;
	}

	AuditedControllers += 1;
	FSlateInputFocusSnapshot Focus = SlateRuntime::GetPlayerInputAndFocusState(PC);
	bool bDialogueOpen = (Focus.VisibleDialogueWidgetCount > 0 || PC.ActorHasTag(FName("State:InDialogue")));

	bool bUiOnlyWithoutMenu = (!bDialogueOpen && !Focus.bHasVisibleModalUi && Focus.InputModeName == "UIOnly");
	bool bFocusedCollapsedWidget = (Focus.bHasFocusedWidget && !Focus.bFocusedWidgetVisible);
	bool bMouseCaptureLostInGameMode = (!bDialogueOpen && !Focus.bHasVisibleModalUi && Focus.InputModeName == "GameOnly" && !Focus.bViewportHasMouseCapture);

	if (bUiOnlyWithoutMenu || bFocusedCollapsedWidget || bMouseCaptureLostInGameMode)
	{
		FJsonObject Entry;
		Entry.SetStringField("playerController", PC.GetActorNameOrLabel());
		Entry.SetStringField("inputMode", Focus.InputModeName);
		Entry.SetStringField("focusedWidget", Focus.FocusedWidgetName);
		Entry.SetBoolField("uiOnlyWithoutMenu", bUiOnlyWithoutMenu);
		Entry.SetBoolField("focusedCollapsedWidget", bFocusedCollapsedWidget);
		Entry.SetBoolField("mouseCaptureLost", bMouseCaptureLostInGameMode);
		FocusTraps.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedControllers", AuditedControllers);
Report.SetNumberField("focusTrapCount", FocusTraps.Num());
Report.SetArrayField("focusTraps", FocusTraps);

if (FocusTraps.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Dialogue UI focus audit detected {} focus or input-mode handback traps.", FocusTraps.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Dialogue UI focus and input-mode handback audit passed across {} controllers.", AuditedControllers);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
