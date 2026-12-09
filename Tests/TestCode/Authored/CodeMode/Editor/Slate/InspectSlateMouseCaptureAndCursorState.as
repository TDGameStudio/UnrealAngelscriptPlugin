/**
 * @version v1
 * @summary Inspects FSlateApplication mouse captor widgets, drag-and-drop operations, and cursor lock states to diagnose stuck input.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-slate-mouse-capture-and-cursor-state
 */
/**
 * @begin inspect-slate-mouse-capture-and-cursor-state
 * @summary Inspects FSlateApplication mouse captor widgets, drag-and-drop operations, and cursor lock states to diagnose stuck input.
 * @topic CodeMode
 */
if (!FSlateApplication::IsInitialized())
{
	Throw("FSlateApplication is not initialized.");
}

FSlateApplication& SlateApp = FSlateApplication::Get();
const uint32 UserIndex = 0;
const uint32 PointerIndex = 0;

SWidget MouseCaptor = SlateApp.GetMouseCaptor(UserIndex, PointerIndex);
bool bHasMouseCapture = SlateApp.HasAnyMouseCaptor();
bool bIsDragDropping = SlateApp.IsDragDropping();
FVector2D CursorPos = SlateApp.GetCursorPos();
FVector2D LastCursorPos = SlateApp.GetLastCursorPos();
bool bIsMouseAttached = SlateApp.IsMouseAttached();
bool bIsGamepadAttached = SlateApp.IsGamepadAttached();

FJsonObject Report;
Report.SetBoolField("hasAnyMouseCaptor", bHasMouseCapture);
Report.SetStringField("captorWidgetType", MouseCaptor != nullptr ? MouseCaptor.GetTypeAsString() : "None");
Report.SetStringField("captorWidgetTag", MouseCaptor != nullptr ? MouseCaptor.GetTag().ToString() : "None");
Report.SetBoolField("isDragDropping", bIsDragDropping);
Report.SetNumberField("cursorX", CursorPos.X);
Report.SetNumberField("cursorY", CursorPos.Y);
Report.SetNumberField("cursorDeltaX", CursorPos.X - LastCursorPos.X);
Report.SetNumberField("cursorDeltaY", CursorPos.Y - LastCursorPos.Y);
Report.SetBoolField("mouseAttached", bIsMouseAttached);
Report.SetBoolField("gamepadAttached", bIsGamepadAttached);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Slate pointer state: captor={}, dragDrop={}, cursor=({}, {}).", MouseCaptor != nullptr ? MouseCaptor.GetTypeAsString() : "None", bIsDragDropping, CursorPos.X, CursorPos.Y);
/** @end */
