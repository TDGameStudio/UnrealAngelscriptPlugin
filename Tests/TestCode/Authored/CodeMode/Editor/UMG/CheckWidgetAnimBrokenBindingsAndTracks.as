/**
 * @version v1
 * @summary Cross-reference UWidgetAnimation bindings against UWidgetBlueprint::WidgetTree to detect broken tracks targeting deleted widgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-widget-anim-broken-bindings-and-tracks
 */
/**
 * @begin check-widget-anim-broken-bindings-and-tracks
 * @summary Validates every FWidgetAnimationBinding in UWidgetBlueprint::Animations against live WidgetTree widget names.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray BrokenBindings;
int32 TotalBindingsChecked = 0;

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

	TArray<UWidgetAnimation> Animations = WidgetBP.Animations;
	for (int32 AIdx = 0; AIdx < Animations.Num(); ++AIdx)
	{
		UWidgetAnimation Anim = Animations[AIdx];
		if (Anim == nullptr)
		{
			continue;
		}

		TArray<FWidgetAnimationBinding> AnimBindings = Anim.AnimationBindings;
		for (int32 BIdx = 0; BIdx < AnimBindings.Num(); ++BIdx)
		{
			TotalBindingsChecked += 1;
			FWidgetAnimationBinding Binding = AnimBindings[BIdx];
			if (Binding.bIsRootWidget)
			{
				continue;
			}

			UWidget TargetWidget = Tree.FindWidget(Binding.WidgetName);
			if (TargetWidget == nullptr)
			{
				FJsonObject Broken;
				Broken.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
				Broken.SetStringField("animationName", Anim.GetName());
				Broken.SetStringField("missingWidgetName", Binding.WidgetName.ToString());
				Broken.SetStringField("slotWidgetName", Binding.SlotWidgetName.ToString());
				BrokenBindings.AddObject(Broken);
			}
		}
	}
}

Report.SetNumberField("totalAnimationBindingsChecked", TotalBindingsChecked);
Report.SetNumberField("brokenBindingCount", BrokenBindings.Num());
Report.SetArrayField("brokenBindings", BrokenBindings);

if (BrokenBindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} broken FWidgetAnimationBinding tracks out of {} checked.", BrokenBindings.Num(), TotalBindingsChecked);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} FWidgetAnimationBinding targets resolved cleanly in WidgetTree.", TotalBindingsChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
