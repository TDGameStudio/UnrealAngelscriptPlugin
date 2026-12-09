/**
 * @version v1
 * @summary Runs a Playwright-style SlateInspector menu flow verifying hover, click, modal transition, and focus handoff.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-menu-navigation-with-slate-inspector
 */
/**
 * @begin verify-menu-navigation-with-slate-inspector
 * @summary Runs a Playwright-style SlateInspector menu flow verifying hover, click, modal transition, and focus handoff.
 * @topic CodeMode
 */
if (!FSlateApplication::IsInitialized())
{
	Throw("FSlateApplication is not initialized for SlateInspector UI verification.");
}

SWidget SettingsBtn = SlateInspector::FindWidgetByTag(FName("Btn_OpenSettings"));
if (SettingsBtn == nullptr)
{
	Throw("Expected menu button 'Btn_OpenSettings' was not found in the active Slate tree.");
}

bool bVisibleBefore = SettingsBtn.GetVisibility().IsVisible();
bool bEnabledBefore = SettingsBtn.IsEnabled();

SlateInspector::HoverWidget(SettingsBtn);
bool bHoveredState = SettingsBtn.IsHovered();

SlateInspector::ClickWidget(SettingsBtn);
bool bModalOpened = SlateInspector::WaitForWidgetByTag(FName("Panel_SettingsModal"), 2.0f);

SWidget ModalPanel = SlateInspector::FindWidgetByTag(FName("Panel_SettingsModal"));
SWidget FocusedAfterClick = FSlateApplication::Get().GetUserFocusedWidget(0);
bool bFocusMovedInsideModal = ModalPanel != nullptr && FocusedAfterClick != nullptr && SlateInspector::IsDescendantOf(FocusedAfterClick, ModalPanel);

FJsonObject Report;
Report.SetBoolField("buttonVisible", bVisibleBefore);
Report.SetBoolField("buttonEnabled", bEnabledBefore);
Report.SetBoolField("hoverStateObserved", bHoveredState);
Report.SetBoolField("settingsModalOpened", bModalOpened);
Report.SetBoolField("focusTransferredToModal", bFocusMovedInsideModal);
Report.SetStringField("focusedWidgetType", FocusedAfterClick != nullptr ? FocusedAfterClick.GetTypeAsString() : "None");

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "SlateInspector menu navigation check: modalOpened={}, focusTransferred={}.", bModalOpened, bFocusMovedInsideModal);
/** @end */
