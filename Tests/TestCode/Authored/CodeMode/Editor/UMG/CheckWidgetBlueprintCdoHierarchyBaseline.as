/**
 * @version v1
 * @summary Inventories Widget Blueprint CDOs to detect widgets inheriting directly from raw UUserWidget instead of project base classes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-widget-blueprint-cdo-hierarchy-baseline
 */
/**
 * @begin check-widget-blueprint-cdo-hierarchy-baseline
 * @summary Enumerates Widget Blueprint CDOs via IAssetRegistry::GetWidgetBlueprintCDOsByParentClass and reports parent class distribution.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonArray DirectRawWidgets;
TMap<FString, int32> ParentClassCounts;
int32 AuditedWidgets = 0;

for (int32 Index = 0; Index < WidgetCDOs.Num(); ++Index)
{
	UUserWidget WidgetCDO = Cast<UUserWidget>(WidgetCDOs[Index]);
	if (WidgetCDO == nullptr)
	{
		continue;
	}

	AuditedWidgets += 1;
	UClass WidgetClass = WidgetCDO.GetClass();
	UClass SuperClass = WidgetClass.GetSuperClass();
	FString SuperName = SuperClass != nullptr ? FString::Format("{}", SuperClass.GetName()) : "None";

	int32 ExistingCount = 0;
	ParentClassCounts.Find(SuperName, ExistingCount);
	ParentClassCounts.Add(SuperName, ExistingCount + 1);

	if (SuperClass == UUserWidget::StaticClass())
	{
		FJsonObject Entry;
		Entry.SetStringField("widgetClassPath", WidgetClass.GetPathName());
		Entry.SetStringField("widgetName", FString::Format("{}", WidgetClass.GetName()));
		DirectRawWidgets.AddObject(Entry);
	}
}

FJsonObject ParentBreakdown;
TArray<FString> ParentKeys;
ParentClassCounts.GetKeys(ParentKeys);
for (int32 KeyIdx = 0; KeyIdx < ParentKeys.Num(); ++KeyIdx)
{
	FString MapKey = ParentKeys[KeyIdx];
	int32 MapValue = 0;
	if (ParentClassCounts.Find(MapKey, MapValue))
	{
		ParentBreakdown.SetNumberField(MapKey, MapValue);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedWidgetCDOs", AuditedWidgets);
Report.SetNumberField("directRawUserWidgetCount", DirectRawWidgets.Num());
Report.SetObjectField("parentClassBreakdown", ParentBreakdown);
Report.SetArrayField("directRawWidgets", DirectRawWidgets);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Widget Blueprint CDOs: {} inherit directly from raw UUserWidget.", AuditedWidgets, DirectRawWidgets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
