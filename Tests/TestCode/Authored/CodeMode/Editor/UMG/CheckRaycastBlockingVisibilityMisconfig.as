/**
 * @version v1
 * @summary Audit non-interactive widgets in UWidgetBlueprint::WidgetTree that are misconfigured as Visible and block Slate raycasts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-raycast-blocking-visibility-misconfig
 */
/**
 * @begin check-raycast-blocking-visibility-misconfig
 * @summary Identifies passive display and container widgets set to ESlateVisibility::Visible instead of HitTestInvisible or SelfHitTestInvisible.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray RaycastBlockers;
int32 ScannedBlueprints = 0;
int32 ScannedPassiveWidgets = 0;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Assets[Idx].GetAsset());
	if (WidgetBP == nullptr)
	{
		continue;
	}

	UWidgetTree Tree = UMGAudit::GetWidgetTree(WidgetBP);
	if (Tree == nullptr)
	{
		continue;
	}

	ScannedBlueprints += 1;
	TArray<UWidget> AllWidgets;
	Tree.GetAllWidgets(AllWidgets);

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UWidget Widget = AllWidgets[WIdx];
		if (Widget == nullptr)
		{
			continue;
		}

		bool bIsPassiveLeaf = Cast<UTextBlock>(Widget) != nullptr
			|| Cast<UImage>(Widget) != nullptr
			|| Cast<USpacer>(Widget) != nullptr
			|| Cast<UProgressBar>(Widget) != nullptr;
		bool bIsPassivePanel = Cast<UCanvasPanel>(Widget) != nullptr
			|| Cast<UOverlay>(Widget) != nullptr
			|| Cast<UVerticalBox>(Widget) != nullptr
			|| Cast<UHorizontalBox>(Widget) != nullptr;

		if (!bIsPassiveLeaf && !bIsPassivePanel)
		{
			continue;
		}

		ScannedPassiveWidgets += 1;
		if (Widget.GetVisibility() == ESlateVisibility::Visible)
		{
			FJsonObject Blocker;
			Blocker.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			Blocker.SetStringField("widgetName", Widget.GetName());
			Blocker.SetStringField("widgetClass", Widget.GetClass().GetName());
			Blocker.SetStringField("recommendedVisibility", bIsPassivePanel ? "SelfHitTestInvisible" : "HitTestInvisible");
			RaycastBlockers.AddObject(Blocker);
		}
	}
}

Report.SetNumberField("scannedWidgetBlueprints", ScannedBlueprints);
Report.SetNumberField("scannedPassiveWidgets", ScannedPassiveWidgets);
Report.SetNumberField("raycastBlockerCount", RaycastBlockers.Num());
Report.SetArrayField("raycastBlockers", RaycastBlockers);

UE_LOGFMT(LogAngelscript, Log, "Found {} passive widgets with raycast-blocking Visible flag out of {} checked.", RaycastBlockers.Num(), ScannedPassiveWidgets);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
