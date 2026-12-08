/**
 * @version v1
 * @summary Builds a non-hit-testable top-right notification toast stack WidgetBlueprint with severity-tinted cards and a slide-in WidgetAnimation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * build-notification-toast-stack-widget
 */
/**
 * @begin build-notification-toast-stack-widget
 * @summary Creates WBP_HUD_ToastStack with a HitTestInvisible VerticalBox container, three reusable severity toast slots, and a compiled UWidgetAnimation entry.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/HUD";
FString AssetName = "WBP_HUD_ToastStack";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create toast stack WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UCanvasPanel RootCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), FName("RootCanvas"));
RootCanvas.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
Tree.RootWidget = RootCanvas;

UVerticalBox ToastQueue = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("ToastQueueBox"));
ToastQueue.SetVisibility(ESlateVisibility::HitTestInvisible);
ToastQueue.bIsVariable = true;

UCanvasPanelSlot QueueSlot = RootCanvas.AddChildToCanvas(ToastQueue);
QueueSlot.SetAnchors(FAnchors(1.0f, 0.0f, 1.0f, 0.0f));
QueueSlot.SetAlignment(FVector2D(1.0f, 0.0f));
QueueSlot.SetPosition(FVector2D(-24.0f, 24.0f));
QueueSlot.SetSize(FVector2D(360.0f, 260.0f));

TArray<FString> Severities;
Severities.Add("Info");
Severities.Add("Warning");
Severities.Add("Achievement");

TArray<FLinearColor> TintColors;
TintColors.Add(FLinearColor(0.10f, 0.24f, 0.42f, 0.90f));
TintColors.Add(FLinearColor(0.45f, 0.26f, 0.05f, 0.92f));
TintColors.Add(FLinearColor(0.14f, 0.36f, 0.22f, 0.92f));

FJsonArray ToastSlots;
for (int32 Index = 0; Index < Severities.Num(); ++Index)
{
	FString Tag = Severities[Index];
	UBorder ToastCard = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName(FString::Format("ToastCard_{}", Tag)));
	ToastCard.SetBrushColor(TintColors[Index]);
	ToastCard.SetPadding(FMargin(14.0f, 10.0f, 14.0f, 10.0f));
	ToastCard.SetVisibility(ESlateVisibility::Collapsed);
	ToastCard.bIsVariable = true;

	UHorizontalBox CardRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName(FString::Format("Row_{}", Tag)));
	ToastCard.SetContent(CardRow);

	USizeBox IconBox = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName(FString::Format("IconSize_{}", Tag)));
	IconBox.SetWidthOverride(28.0f);
	IconBox.SetHeightOverride(28.0f);
	UImage ToastIcon = Tree.ConstructWidget<UImage>(UImage::StaticClass(), FName(FString::Format("Img_Toast_{}", Tag)));
	ToastIcon.bIsVariable = true;
	IconBox.SetContent(ToastIcon);
	UHorizontalBoxSlot IconSlot = CardRow.AddChildToHorizontalBox(IconBox);
	IconSlot.SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));

	UTextBlock MsgText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_Toast_{}", Tag)));
	MsgText.SetText(FText::FromString(FString::Format("{} notification message", Tag)));
	MsgText.SetAutoWrapText(true);
	MsgText.bIsVariable = true;
	UHorizontalBoxSlot MsgSlot = CardRow.AddChildToHorizontalBox(MsgText);
	MsgSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UVerticalBoxSlot CardSlot = ToastQueue.AddChildToVerticalBox(ToastCard);
	CardSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	ToastSlots.AddString(ToastCard.GetName());
}

// Register slide-in fade animation on the WidgetBlueprint
UWidgetAnimation SlideInAnim = NewObject<UWidgetAnimation>(WidgetBP, FName("Anim_ToastSlideIn"));
SlideInAnim.MovieScene = NewObject<UMovieScene>(SlideInAnim, FName("Anim_ToastSlideIn_MovieScene"));
SlideInAnim.MovieScene.SetDisplayRate(FFrameRate(60, 1));
SlideInAnim.MovieScene.SetPlaybackRange(FFrameNumber(0), 24);
WidgetBP.Animations.Add(SlideInAnim);

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("toastTemplateCount", ToastSlots.Num());
Report.SetArrayField("toastTemplates", ToastSlots);
Report.SetNumberField("animationCount", WidgetBP.Animations.Num());

UE_LOGFMT(LogAngelscript, Log, "Built notification toast stack {} with {} severity cards and slide-in animation.", WidgetBP.GetPathName(), ToastSlots.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
