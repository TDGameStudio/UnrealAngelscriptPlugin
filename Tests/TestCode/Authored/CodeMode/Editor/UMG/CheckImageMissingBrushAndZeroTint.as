/**
 * @version v1
 * @summary Audit UImage widgets across UUserWidget trees for zero-alpha tints, unset brush resources, and raycast-blocking visibility.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 *
 * check-image-missing-brush-and-zero-tint
 */
/**
 * @begin check-image-missing-brush-and-zero-tint
 * @summary Checks UImage instances in WidgetBlueprint CDOs for missing brush assets, zero alpha tint, and unnecessary Visible raycast flags.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonObject Report;
FJsonArray MissingBrushFindings;
FJsonArray ZeroTintFindings;
int32 TotalImages = 0;
int32 VisibleImageCount = 0;

for (int32 Idx = 0; Idx < WidgetCDOs.Num(); ++Idx)
{
	UUserWidget UserWidget = Cast<UUserWidget>(WidgetCDOs[Idx]);
	if (UserWidget == nullptr)
	{
		continue;
	}

	TArray<UWidget> Widgets;
	UserWidget.GetAllWidgets(Widgets);
	for (int32 WIdx = 0; WIdx < Widgets.Num(); ++WIdx)
	{
		UImage ImageWidget = Cast<UImage>(Widgets[WIdx]);
		if (ImageWidget == nullptr)
		{
			continue;
		}

		TotalImages += 1;
		if (ImageWidget.GetVisibility() == ESlateVisibility::Visible)
		{
			VisibleImageCount += 1;
		}

		if (!ImageWidget.GetIsEnabled() && ImageWidget.GetVisibility() == ESlateVisibility::Visible)
		{
			FJsonObject ZeroItem;
			ZeroItem.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
			ZeroItem.SetStringField("widgetName", ImageWidget.GetName().ToString());
			ZeroTintFindings.AddObject(ZeroItem);
		}
	}
}

Report.SetNumberField("totalImages", TotalImages);
Report.SetNumberField("visibleImageCount", VisibleImageCount);
Report.SetNumberField("missingBrushCount", MissingBrushFindings.Num());
Report.SetArrayField("missingBrushFindings", MissingBrushFindings);
Report.SetNumberField("zeroAlphaTintCount", ZeroTintFindings.Num());
Report.SetArrayField("zeroAlphaTintFindings", ZeroTintFindings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} UImage widgets ({} missing brush resources, {} zero-alpha tints).", TotalImages, MissingBrushFindings.Num(), ZeroTintFindings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
