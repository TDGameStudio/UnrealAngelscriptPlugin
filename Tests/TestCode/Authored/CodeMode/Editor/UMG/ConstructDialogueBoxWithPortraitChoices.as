/**
 * @version v1
 * @summary Constructs a narrative dialogue box WidgetBlueprint with speaker portrait, RichTextBlock transcript, and branching choice button list.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * construct-dialogue-box-with-portrait-and-choices
 */
/**
 * @begin construct-dialogue-box-with-portrait-and-choices
 * @summary Creates WBP_HUD_DialogueBox anchored to the lower screen band with speaker portrait image, rich dialogue line, and four pre-wired response buttons.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/Narrative";
FString AssetName = "WBP_HUD_DialogueBox";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create dialogue WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UCanvasPanel RootCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), FName("RootCanvas"));
Tree.RootWidget = RootCanvas;

UBorder DialoguePanel = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("DialoguePanelBorder"));
DialoguePanel.SetBrushColor(FLinearColor(0.04f, 0.04f, 0.07f, 0.88f));
DialoguePanel.SetPadding(FMargin(24.0f, 18.0f, 24.0f, 18.0f));

UCanvasPanelSlot PanelSlot = RootCanvas.AddChildToCanvas(DialoguePanel);
PanelSlot.SetAnchors(FAnchors(0.12f, 1.0f, 0.88f, 1.0f));
PanelSlot.SetAlignment(FVector2D(0.5f, 1.0f));
PanelSlot.SetOffsets(FMargin(0.0f, -260.0f, 0.0f, 230.0f));

UHorizontalBox ContentRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("DialogueContentRow"));
DialoguePanel.SetContent(ContentRow);

USizeBox PortraitFrame = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName("PortraitSizeBox"));
PortraitFrame.SetWidthOverride(164.0f);
PortraitFrame.SetHeightOverride(164.0f);
UHorizontalBoxSlot PortraitSlot = ContentRow.AddChildToHorizontalBox(PortraitFrame);
PortraitSlot.SetPadding(FMargin(0.0f, 0.0f, 20.0f, 0.0f));
PortraitSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);

UImage SpeakerPortrait = Tree.ConstructWidget<UImage>(UImage::StaticClass(), FName("Img_SpeakerPortrait"));
SpeakerPortrait.bIsVariable = true;
PortraitFrame.SetContent(SpeakerPortrait);

UVerticalBox TranscriptColumn = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("TranscriptColumn"));
UHorizontalBoxSlot TranscriptSlot = ContentRow.AddChildToHorizontalBox(TranscriptColumn);
TranscriptSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));

UTextBlock SpeakerName = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_SpeakerName"));
SpeakerName.SetText(FText::FromString("Archivist Lyra"));
SpeakerName.bIsVariable = true;
UVerticalBoxSlot NameSlot = TranscriptColumn.AddChildToVerticalBox(SpeakerName);
NameSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));

URichTextBlock DialogueBody = Tree.ConstructWidget<URichTextBlock>(URichTextBlock::StaticClass(), FName("RichTxt_DialogueBody"));
DialogueBody.SetText(FText::FromString("The vault seal has weakened since the eclipse."));
DialogueBody.SetAutoWrapText(true);
DialogueBody.bIsVariable = true;
UVerticalBoxSlot BodySlot = TranscriptColumn.AddChildToVerticalBox(DialogueBody);
BodySlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));

UVerticalBox ChoiceList = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("BranchChoiceList"));
ChoiceList.bIsVariable = true;
UCanvasPanelSlot ChoiceSlot = RootCanvas.AddChildToCanvas(ChoiceList);
ChoiceSlot.SetAnchors(FAnchors(0.55f, 1.0f, 0.88f, 1.0f));
ChoiceSlot.SetAlignment(FVector2D(1.0f, 1.0f));
ChoiceSlot.SetOffsets(FMargin(0.0f, -450.0f, 0.0f, 170.0f));

FJsonArray ChoiceButtons;
for (int32 ChoiceIdx = 0; ChoiceIdx < 4; ++ChoiceIdx)
{
	UButton ChoiceBtn = Tree.ConstructWidget<UButton>(UButton::StaticClass(), FName(FString::Format("Btn_Choice_{}", ChoiceIdx)));
	ChoiceBtn.bIsVariable = true;
	UTextBlock ChoiceLabel = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_Choice_{}", ChoiceIdx)));
	ChoiceLabel.SetText(FText::FromString(FString::Format("Dialogue Option {}", ChoiceIdx + 1)));
	ChoiceLabel.bIsVariable = true;
	ChoiceBtn.SetContent(ChoiceLabel);

	UVerticalBoxSlot ItemSlot = ChoiceList.AddChildToVerticalBox(ChoiceBtn);
	ItemSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
	ChoiceButtons.AddString(ChoiceBtn.GetName());
}

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("choiceButtonCount", ChoiceButtons.Num());
Report.SetArrayField("choiceButtons", ChoiceButtons);

UE_LOGFMT(LogAngelscript, Log, "Constructed dialogue box widget {} with portrait and {} choice slots.", WidgetBP.GetPathName(), ChoiceButtons.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
