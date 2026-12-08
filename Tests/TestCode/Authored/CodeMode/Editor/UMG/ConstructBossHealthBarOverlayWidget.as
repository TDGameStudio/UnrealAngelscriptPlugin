/**
 * @version v1
 * @summary Constructs a top-center boss encounter health bar WidgetBlueprint with dual delayed-damage ProgressBars, phase notches, and debuff icon tray.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * construct-boss-health-bar-overlay-widget
 */
/**
 * @begin construct-boss-health-bar-overlay-widget
 * @summary Builds WBP_HUD_BossHealthBar with boss title/epithet labels, stacked damage-trail and live HP ProgressBars, phase dividers, and status-effect box.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/HUD";
FString AssetName = "WBP_HUD_BossHealthBar";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create boss health bar WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UCanvasPanel RootCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), FName("RootCanvas"));
Tree.RootWidget = RootCanvas;

UVerticalBox BossContainer = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("BossHudContainer"));
UCanvasPanelSlot ContainerSlot = RootCanvas.AddChildToCanvas(BossContainer);
ContainerSlot.SetAnchors(FAnchors(0.5f, 0.0f, 0.5f, 0.0f));
ContainerSlot.SetAlignment(FVector2D(0.5f, 0.0f));
ContainerSlot.SetPosition(FVector2D(0.0f, 44.0f));
ContainerSlot.SetSize(FVector2D(820.0f, 110.0f));

UTextBlock BossName = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_BossName"));
BossName.SetText(FText::FromString("MALAKOR, THE ASHEN WARDEN"));
BossName.bIsVariable = true;
UVerticalBoxSlot NameSlot = BossContainer.AddChildToVerticalBox(BossName);
NameSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
NameSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));

USizeBox BarSize = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName("BossBarSizeBox"));
BarSize.SetHeightOverride(24.0f);
BossContainer.AddChildToVerticalBox(BarSize);

UOverlay BarStack = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass(), FName("DualBarOverlay"));
BarSize.SetContent(BarStack);

// Delayed damage trail layer
UProgressBar TrailBar = Tree.ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), FName("PB_BossDamageTrail"));
TrailBar.SetFillColorAndOpacity(FLinearColor(0.95f, 0.65f, 0.18f, 0.90f));
TrailBar.SetPercent(1.0f);
TrailBar.bIsVariable = true;
UOverlaySlot TrailSlot = BarStack.AddChildToOverlay(TrailBar);
TrailSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
TrailSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);

// Live HP fill layer
UProgressBar LiveHealthBar = Tree.ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), FName("PB_BossHealthLive"));
LiveHealthBar.SetFillColorAndOpacity(FLinearColor(0.76f, 0.08f, 0.12f, 1.0f));
LiveHealthBar.SetPercent(1.0f);
LiveHealthBar.bIsVariable = true;
UOverlaySlot LiveSlot = BarStack.AddChildToOverlay(LiveHealthBar);
LiveSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
LiveSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);

// Phase threshold notch strip (33% and 66%)
UHorizontalBox PhaseNotchRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("PhaseNotchOverlay"));
UOverlaySlot NotchOverlaySlot = BarStack.AddChildToOverlay(PhaseNotchRow);
NotchOverlaySlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
NotchOverlaySlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);

for (int32 Seg = 0; Seg < 3; ++Seg)
{
	USpacer SegmentSpacer = Tree.ConstructWidget<USpacer>(USpacer::StaticClass(), FName(FString::Format("Spacer_PhaseSeg_{}", Seg)));
	UHorizontalBoxSlot SegSlot = PhaseNotchRow.AddChildToHorizontalBox(SegmentSpacer);
	SegSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	if (Seg < 2)
	{
		UBorder NotchMark = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName(FString::Format("Border_PhaseNotch_{}", Seg)));
		NotchMark.SetBrushColor(FLinearColor(0.02f, 0.02f, 0.02f, 0.95f));
		NotchMark.SetPadding(FMargin(1.5f, 0.0f, 1.5f, 0.0f));
		PhaseNotchRow.AddChildToHorizontalBox(NotchMark);
	}
}

UHorizontalBox DebuffTray = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("BossDebuffIconTray"));
DebuffTray.bIsVariable = true;
UVerticalBoxSlot DebuffSlot = BossContainer.AddChildToVerticalBox(DebuffTray);
DebuffSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
DebuffSlot.SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("phaseNotchCount", 2);
Report.SetBoolField("hasDelayedDamageTrail", true);
Report.SetBoolField("hasDebuffTray", true);

UE_LOGFMT(LogAngelscript, Log, "Constructed boss health bar overlay {} with dual-layer bars and 2 phase notches.", WidgetBP.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
