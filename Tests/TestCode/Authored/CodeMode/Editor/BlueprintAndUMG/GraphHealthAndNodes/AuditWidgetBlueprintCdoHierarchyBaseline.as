/**
 * @version v1
 * @summary Inventories Widget Blueprint CDOs to detect widgets inheriting directly from raw UUserWidget instead of project base classes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AssetRegistry
 *
 * audit-widget-blueprint-cdo-hierarchy-baseline
 */
/**
 * @begin audit-widget-blueprint-cdo-hierarchy-baseline
 * @summary Enumerates Widget Blueprint CDOs via AssetRegistry::GetWidgetBlueprintCDOsByParentClass and reports parent class distribution.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
AssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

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
	FString SuperName = SuperClass != nullptr ? f"{SuperClass.GetName()}" : "None";

	int32 ExistingCount = 0;
	ParentClassCounts.Find(SuperName, ExistingCount);
	ParentClassCounts.Add(SuperName, ExistingCount + 1);

	if (SuperClass == UUserWidget::StaticClass())
	{
		FJsonObject Entry;
		Entry.SetStringField("widgetClassPath", WidgetClass.GetPathName());
		Entry.SetStringField("widgetName", f"{WidgetClass.GetName()}");
		DirectRawWidgets.AddObject(Entry);
	}
}

FJsonObject ParentBreakdown;
for (auto MapKey, auto MapValue : ParentClassCounts)
{
	ParentBreakdown.SetNumberField(MapKey, MapValue);
}

FJsonObject Report;
Report.SetNumberField("auditedWidgetCDOs", AuditedWidgets);
Report.SetNumberField("directRawUserWidgetCount", DirectRawWidgets.Num());
Report.SetObjectField("parentClassBreakdown", ParentBreakdown);
Report.SetArrayField("directRawWidgets", DirectRawWidgets);

Log(f"Audited {AuditedWidgets} Widget Blueprint CDOs: {DirectRawWidgets.Num()} inherit directly from raw UUserWidget.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
