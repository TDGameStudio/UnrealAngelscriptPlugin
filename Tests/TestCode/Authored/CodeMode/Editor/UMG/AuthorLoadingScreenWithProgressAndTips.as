/**
 * @version v1
 * @summary Authors a full-screen loading screen WidgetBlueprint with backdrop artwork, Throbber spinner, bottom progress bar, and rotating tip text.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * author-loading-screen-with-progress-and-tips
 */
/**
 * @begin author-loading-screen-with-progress-and-tips
 * @summary Scaffolds WBP_Screen_Loading containing a stretched key-art UImage, bottom footer bar with UProgressBar, UThrobber, percent label, and auto-wrapped tip block.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/Screens";
FString AssetName = "WBP_Screen_Loading";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create loading screen WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UOverlay RootOverlay = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass(), FName("LoadingRootOverlay"));
Tree.RootWidget = RootOverlay;

UImage SplashBackdrop = Tree.ConstructWidget<UImage>(UImage::StaticClass(), FName("Img_LoadingBackdrop"));
SplashBackdrop.SetColorAndOpacity(FLinearColor(0.08f, 0.09f, 0.12f, 1.0f));
SplashBackdrop.bIsVariable = true;
UOverlaySlot BackdropSlot = RootOverlay.AddChildToOverlay(SplashBackdrop);
BackdropSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
BackdropSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);

UBorder FooterBand = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("LoadingFooterBand"));
FooterBand.SetBrushColor(FLinearColor(0.02f, 0.02f, 0.04f, 0.82f));
FooterBand.SetPadding(FMargin(56.0f, 24.0f, 56.0f, 28.0f));
UOverlaySlot FooterSlot = RootOverlay.AddChildToOverlay(FooterBand);
FooterSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
FooterSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Bottom);

UVerticalBox FooterStack = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("FooterStack"));
FooterBand.SetContent(FooterStack);

UHorizontalBox StatusRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("LoadingStatusRow"));
UVerticalBoxSlot StatusSlot = FooterStack.AddChildToVerticalBox(StatusRow);
StatusSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));

UThrobber Spinner = Tree.ConstructWidget<UThrobber>(UThrobber::StaticClass(), FName("Throbber_LoadingSpin"));
Spinner.SetNumberOfPieces(5);
Spinner.bIsVariable = true;
UHorizontalBoxSlot SpinSlot = StatusRow.AddChildToHorizontalBox(Spinner);
SpinSlot.SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
SpinSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);

UTextBlock MapTitle = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_DestinationMap"));
MapTitle.SetText(FText::FromString("Loading: Sunken Observatory"));
MapTitle.bIsVariable = true;
UHorizontalBoxSlot MapSlot = StatusRow.AddChildToHorizontalBox(MapTitle);
MapSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));
MapSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);

UTextBlock PercentLabel = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_LoadPercent"));
PercentLabel.SetText(FText::FromString("0%"));
PercentLabel.bIsVariable = true;
StatusRow.AddChildToHorizontalBox(PercentLabel);

USizeBox BarHeightBox = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName("ProgressBarHeight"));
BarHeightBox.SetHeightOverride(10.0f);
UVerticalBoxSlot BarBoxSlot = FooterStack.AddChildToVerticalBox(BarHeightBox);
BarBoxSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));

UProgressBar LoadProgress = Tree.ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), FName("PB_LoadProgress"));
LoadProgress.SetFillColorAndOpacity(FLinearColor(0.95f, 0.72f, 0.20f, 1.0f));
LoadProgress.SetPercent(0.0f);
LoadProgress.bIsVariable = true;
BarHeightBox.SetContent(LoadProgress);

UTextBlock TipText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_GameplayTip"));
TipText.SetText(FText::FromString("Tip: Parry heavy attacks right before impact to stagger armored foes."));
TipText.SetAutoWrapText(true);
TipText.bIsVariable = true;
FooterStack.AddChildToVerticalBox(TipText);

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetBoolField("hasThrobber", true);
Report.SetBoolField("hasProgressBar", true);
Report.SetBoolField("hasTipText", true);

UE_LOGFMT(LogAngelscript, Log, "Authored loading screen widget at {}.", WidgetBP.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
