/**
 * @version v1
 * @summary Captures FSlateApplication keyboard and gamepad focus path ancestry to diagnose lost UI focus states.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * debug-slate-keyboard-and-gamepad-focus-path
 */
/**
 * @begin debug-slate-keyboard-and-gamepad-focus-path
 * @summary Captures FSlateApplication keyboard and gamepad focus path ancestry to diagnose lost UI focus states.
 * @topic CodeMode
 */
if (!FSlateApplication::IsInitialized())
{
	Throw("FSlateApplication is not initialized.");
}

FSlateApplication& SlateApp = FSlateApplication::Get();
const uint32 PrimaryUserIndex = 0;

SWidget FocusedWidget = SlateApp.GetUserFocusedWidget(PrimaryUserIndex);
SWindow ActiveModal = SlateApp.GetActiveModalWindow();

FJsonArray FocusAncestry;
FString FocusedType = "None";
bool bFocusedIsViewport = false;

if (FocusedWidget != nullptr)
{
	FocusedType = FocusedWidget.GetTypeAsString();
	bFocusedIsViewport = FocusedType.Contains("SViewport");

	FWidgetPath FocusPath;
	if (SlateApp.FindPathToWidget(FocusedWidget, FocusPath))
	{
		for (int32 i = 0; i < FocusPath.Widgets.Num(); ++i)
		{
			SWidget Ancestor = FocusPath.Widgets[i].Widget;
			FJsonObject Step;
			Step.SetNumberField("level", i);
			Step.SetStringField("type", Ancestor.GetTypeAsString());
			Step.SetStringField("tag", Ancestor.GetTag().ToString());
			Step.SetBoolField("supportsFocus", Ancestor.SupportsKeyboardFocus());
			Step.SetBoolField("isEnabled", Ancestor.IsEnabled());
			FocusAncestry.AddObject(Step);
		}
	}
}

FJsonObject Report;
Report.SetBoolField("hasFocusedWidget", FocusedWidget != nullptr);
Report.SetStringField("focusedWidgetType", FocusedType);
Report.SetBoolField("focusLostToViewport", bFocusedIsViewport);
Report.SetBoolField("hasActiveModalWindow", ActiveModal != nullptr);
Report.SetArrayField("focusPath", FocusAncestry);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Slate user 0 focus: {} (path depth={}, modalActive={}).", FocusedType, FocusAncestry.Num(), ActiveModal != nullptr);
/** @end */
