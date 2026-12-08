/**
 * @version v1
 * @summary Audit WidgetBlueprint CDOs under /Game/UI to report class inheritance depth, rootability, and transient flags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 *
 * check-widget-blueprint-cdo-hierarchy
 */
/**
 * @begin check-widget-blueprint-cdo-hierarchy
 * @summary Enumerates WidgetBlueprint CDOs derived from UUserWidget and analyzes their class hierarchy and root widget presence.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonObject Report;
Report.SetNumberField("totalWidgetCDOs", WidgetCDOs.Num());

FJsonArray DeepHierarchies;
FJsonArray MissingRootWidgets;
int32 MaxInheritanceDepth = 0;
int32 RootedCount = 0;
int32 TransientCount = 0;

for (int32 Idx = 0; Idx < WidgetCDOs.Num(); ++Idx)
{
	UUserWidget WidgetCDO = Cast<UUserWidget>(WidgetCDOs[Idx]);
	if (WidgetCDO == nullptr)
	{
		continue;
	}

	if (WidgetCDO.GetIsRooted())
	{
		RootedCount += 1;
	}
	if (WidgetCDO.IsTransient())
	{
		TransientCount += 1;
	}

	UClass CurrentClass = WidgetCDO.GetClass();
	int32 Depth = 0;
	while (CurrentClass != nullptr && CurrentClass != UUserWidget::StaticClass())
	{
		Depth += 1;
		CurrentClass = CurrentClass.GetSuperClass();
	}

	if (Depth > MaxInheritanceDepth)
	{
		MaxInheritanceDepth = Depth;
	}

	if (Depth >= 4)
	{
		FJsonObject DeepItem;
		DeepItem.SetStringField("path", WidgetCDO.GetPathName());
		DeepItem.SetStringField("className", WidgetCDO.GetClass().GetName().ToString());
		DeepItem.SetNumberField("inheritanceDepth", Depth);
		DeepHierarchies.AddObject(DeepItem);
	}

	if (WidgetCDO.GetRootWidget() == nullptr)
	{
		MissingRootWidgets.AddString(WidgetCDO.GetPathName());
	}
}

Report.SetNumberField("maxInheritanceDepth", MaxInheritanceDepth);
Report.SetNumberField("rootedCount", RootedCount);
Report.SetNumberField("transientCount", TransientCount);
Report.SetNumberField("deepHierarchyCount", DeepHierarchies.Num());
Report.SetArrayField("deepHierarchies", DeepHierarchies);
Report.SetNumberField("missingRootWidgetCount", MissingRootWidgets.Num());
Report.SetArrayField("missingRootWidgets", MissingRootWidgets);

UE_LOGFMT(LogAngelscript, Log, "Audited {} WidgetBlueprint CDOs (max depth {}, {} deep hierarchies).", WidgetCDOs.Num(), MaxInheritanceDepth, DeepHierarchies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
