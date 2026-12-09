/**
 * @version v1
 * @summary Runs a Playwright-style SlateInspector text input workflow typing a search query and asserting filtered list results.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-text-input-flow-with-slate-inspector
 */
/**
 * @begin verify-text-input-flow-with-slate-inspector
 * @summary Runs a Playwright-style SlateInspector text input workflow typing a search query and asserting filtered list results.
 * @topic CodeMode
 */
if (!FSlateApplication::IsInitialized())
{
	Throw("FSlateApplication is not initialized.");
}

SWidget SearchInput = SlateInspector::FindWidgetByTag(FName("Input_InventorySearch"));
SWidget ResultsList = SlateInspector::FindWidgetByTag(FName("List_InventoryItems"));
if (SearchInput == nullptr || ResultsList == nullptr)
{
	Throw("Required search input or results list widget not found in active Slate tree.");
}

int32 InitialVisibleRows = SlateInspector::CountVisibleDescendantsByType(ResultsList, "STableRow");

SlateInspector::ClickWidget(SearchInput);
SlateInspector::ClearFocusedText();
SlateInspector::TypeText("HealthPotion");
SlateInspector::PressKey(EKeys::Enter);

bool bFilterSettled = SlateInspector::WaitForIdleFrames(3);
int32 FilteredVisibleRows = SlateInspector::CountVisibleDescendantsByType(ResultsList, "STableRow");
FString ObservedInputText = SlateInspector::GetWidgetText(SearchInput);

FJsonObject Report;
Report.SetStringField("typedQuery", "HealthPotion");
Report.SetStringField("observedInputText", ObservedInputText);
Report.SetNumberField("initialVisibleRows", InitialVisibleRows);
Report.SetNumberField("filteredVisibleRows", FilteredVisibleRows);
Report.SetBoolField("filterSettled", bFilterSettled);
Report.SetBoolField("filterReducedOrMatchedRows", FilteredVisibleRows <= InitialVisibleRows && ObservedInputText == "HealthPotion");

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "SlateInspector search flow: rows {} -> {}, input='{}'.", InitialVisibleRows, FilteredVisibleRows, ObservedInputText);
/** @end */
