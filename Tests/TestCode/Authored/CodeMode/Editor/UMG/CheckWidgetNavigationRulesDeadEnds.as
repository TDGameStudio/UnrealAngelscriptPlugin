/**
 * @version v1
 * @summary Audit UWidgetNavigation explicit rules in UWidgetBlueprint::WidgetTree to detect broken target names and self-loop dead ends.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-widget-navigation-rules-dead-ends
 */
/**
 * @begin check-widget-navigation-rules-dead-ends
 * @summary Validates explicit Up, Down, Left, and Right UWidgetNavigation targets against WidgetTree to prevent gamepad focus traps.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray BrokenNavTargets;
FJsonArray SelfLoopNavTargets;
int32 InspectedNavWidgets = 0;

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

	TArray<UWidget> AllWidgets;
	Tree.GetAllWidgets(AllWidgets);
	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UWidget Widget = AllWidgets[WIdx];
		if (Widget == nullptr || Widget.Navigation == nullptr)
		{
			continue;
		}

		InspectedNavWidgets += 1;
		UWidgetNavigation Nav = Widget.Navigation;
		TArray<FWidgetNavigationData> Directions;
		Directions.Add(Nav.Up);
		Directions.Add(Nav.Down);
		Directions.Add(Nav.Left);
		Directions.Add(Nav.Right);

		for (int32 DIdx = 0; DIdx < Directions.Num(); ++DIdx)
		{
			FWidgetNavigationData NavData = Directions[DIdx];
			if (NavData.Rule != EUINavigationRule::Explicit)
			{
				continue;
			}

			if (NavData.WidgetToFocus == Widget.GetFName())
			{
				FJsonObject LoopItem;
				LoopItem.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
				LoopItem.SetStringField("widgetName", Widget.GetName());
				LoopItem.SetStringField("targetName", NavData.WidgetToFocus.ToString());
				SelfLoopNavTargets.AddObject(LoopItem);
			}
			else if (NavData.WidgetToFocus.IsNone() || Tree.FindWidget(NavData.WidgetToFocus) == nullptr)
			{
				FJsonObject BrokenItem;
				BrokenItem.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
				BrokenItem.SetStringField("widgetName", Widget.GetName());
				BrokenItem.SetStringField("missingTarget", NavData.WidgetToFocus.ToString());
				BrokenNavTargets.AddObject(BrokenItem);
			}
		}
	}
}

Report.SetNumberField("inspectedNavWidgets", InspectedNavWidgets);
Report.SetNumberField("brokenNavTargetCount", BrokenNavTargets.Num());
Report.SetArrayField("brokenNavTargets", BrokenNavTargets);
Report.SetNumberField("selfLoopNavCount", SelfLoopNavTargets.Num());
Report.SetArrayField("selfLoopNavTargets", SelfLoopNavTargets);

UE_LOGFMT(LogAngelscript, Log, "Audited {} widgets with navigation metadata ({} broken explicit targets, {} self-loops).", InspectedNavWidgets, BrokenNavTargets.Num(), SelfLoopNavTargets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
