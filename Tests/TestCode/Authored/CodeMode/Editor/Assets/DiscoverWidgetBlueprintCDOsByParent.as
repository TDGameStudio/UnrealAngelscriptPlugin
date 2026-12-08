/**
 * @version v1
 * @summary Discover all WidgetBlueprint CDOs derived from UUserWidget via IAssetRegistry::GetWidgetBlueprintCDOsByParentClass and audit naming and focusability defaults.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * discover-widget-blueprint-cdos-by-parent
 */
/**
 * @begin discover-widget-blueprint-cdos-by-parent
 * @summary Query UUserWidget WidgetBlueprint CDOs and inspect their generated class paths, WBP_ prefix compliance, and focusable defaults.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonArray WidgetSummaries;
int32 FocusableCount = 0;
int32 NonWbpPrefixCount = 0;

for (int32 Index = 0; Index < WidgetCDOs.Num(); ++Index)
{
	UUserWidget WidgetCDO = Cast<UUserWidget>(WidgetCDOs[Index]);
	if (WidgetCDO == nullptr)
	{
		continue;
	}

	FString ClassName = FString::Format("{}", WidgetCDO.GetClass().GetName());
	bool bHasWbpPrefix = ClassName.StartsWith("WBP_");
	if (!bHasWbpPrefix)
	{
		NonWbpPrefixCount += 1;
	}

	bool bIsFocusable = WidgetCDO.IsFocusable();
	if (bIsFocusable)
	{
		FocusableCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("className", ClassName);
	Entry.SetStringField("classPath", WidgetCDO.GetClass().GetPathName());
	Entry.SetBoolField("hasWbpPrefix", bHasWbpPrefix);
	Entry.SetBoolField("isFocusable", bIsFocusable);
	WidgetSummaries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("widgetBlueprintCount", WidgetSummaries.Num());
Report.SetNumberField("focusableCount", FocusableCount);
Report.SetNumberField("nonWbpPrefixCount", NonWbpPrefixCount);
Report.SetArrayField("widgets", WidgetSummaries);

UE_LOGFMT(LogAngelscript, Log, "Discovered {} WidgetBlueprint CDOs ({} focusable, {} missing WBP_ prefix).", WidgetSummaries.Num(), FocusableCount, NonWbpPrefixCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
