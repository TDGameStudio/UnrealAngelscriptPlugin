/**
 * @version v1
 * @summary Inspects UWidgetNavigation rules on focusable menu controls to detect gamepad navigation dead-ends.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-gamepad-navigation-rules-in-menus
 */
/**
 * @begin check-gamepad-navigation-rules-in-menus
 * @summary Inspects UWidgetNavigation rules on focusable menu controls to detect gamepad navigation dead-ends.
 * @topic CodeMode
 */
TArray<FAssetData> MenuAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI/Menus"), MenuAssets, true);

FJsonArray NavigationGaps;
int32 FocusableControlsAudited = 0;

for (int32 i = 0; i < MenuAssets.Num(); ++i)
{
	if (MenuAssets[i].AssetClassPath.GetAssetName() != FName("WidgetBlueprint"))
	{
		continue;
	}

	TArray<UWidget> Widgets;
	UMGAudit::GetWidgetTree(MenuAssets[i].GetSoftObjectPath().ToString(), Widgets);

	for (int32 w = 0; w < Widgets.Num(); ++w)
	{
		UWidget Widget = Widgets[w];
		if (Widget == nullptr)
		{
			continue;
		}

		bool bInteractive = Cast<UButton>(Widget) != nullptr || Cast<USlider>(Widget) != nullptr || Cast<UCheckBox>(Widget) != nullptr;
		if (!bInteractive)
		{
			continue;
		}

		FocusableControlsAudited++;
		UWidgetNavigation Nav = Widget.Navigation;
		bool bAllStopped = false;
		bool bHasBrokenExplicitTarget = false;

		if (Nav != nullptr)
		{
			bAllStopped = Nav.Up.Rule == EUINavigationRule::Stop &&
				Nav.Down.Rule == EUINavigationRule::Stop &&
				Nav.Left.Rule == EUINavigationRule::Stop &&
				Nav.Right.Rule == EUINavigationRule::Stop;

			if ((Nav.Up.Rule == EUINavigationRule::Explicit && Nav.Up.WidgetToFocus == NAME_None) ||
				(Nav.Down.Rule == EUINavigationRule::Explicit && Nav.Down.WidgetToFocus == NAME_None) ||
				(Nav.Left.Rule == EUINavigationRule::Explicit && Nav.Left.WidgetToFocus == NAME_None) ||
				(Nav.Right.Rule == EUINavigationRule::Explicit && Nav.Right.WidgetToFocus == NAME_None))
			{
				bHasBrokenExplicitTarget = true;
			}
		}

		if (bAllStopped || bHasBrokenExplicitTarget)
		{
			FJsonObject Issue;
			Issue.SetStringField("asset", MenuAssets[i].PackageName.ToString());
			Issue.SetStringField("widget", Widget.GetName());
			Issue.SetBoolField("trappedByAllStopRules", bAllStopped);
			Issue.SetBoolField("brokenExplicitNavigationTarget", bHasBrokenExplicitTarget);
			NavigationGaps.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("focusableControlsAudited", FocusableControlsAudited);
Report.SetNumberField("navigationGapCount", NavigationGaps.Num());
Report.SetArrayField("navigationGaps", NavigationGaps);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Audited {} menu controls; detected {} gamepad navigation traps or broken explicit targets.", FocusableControlsAudited, NavigationGaps.Num());
/** @end */
