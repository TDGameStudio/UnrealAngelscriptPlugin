/**
 * @version v1
 * @summary Scaffolds a multiplayer chat window WidgetBlueprint with channel filter tabs, scrollable message feed, and EditableTextBox input bar.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * scaffold-chat-window-with-channel-tabs-widget
 */
/**
 * @begin scaffold-chat-window-with-channel-tabs-widget
 * @summary Creates WBP_HUD_ChatPanel anchored to the bottom-left with All/Party/Guild/Whisper channel tabs, UScrollBox feed, and UEditableTextBox commit input.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/Multiplayer";
FString AssetName = "WBP_HUD_ChatPanel";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create chat panel WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UCanvasPanel RootCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), FName("ChatRootCanvas"));
Tree.RootWidget = RootCanvas;

UBorder ChatBoxFrame = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("ChatWindowBorder"));
ChatBoxFrame.SetBrushColor(FLinearColor(0.03f, 0.04f, 0.06f, 0.76f));
ChatBoxFrame.SetPadding(FMargin(12.0f, 10.0f, 12.0f, 10.0f));
ChatBoxFrame.bIsVariable = true;

UCanvasPanelSlot ChatSlot = RootCanvas.AddChildToCanvas(ChatBoxFrame);
ChatSlot.SetAnchors(FAnchors(0.0f, 1.0f, 0.0f, 1.0f));
ChatSlot.SetAlignment(FVector2D(0.0f, 1.0f));
ChatSlot.SetPosition(FVector2D(24.0f, -180.0f));
ChatSlot.SetSize(FVector2D(440.0f, 270.0f));

UVerticalBox ChatColumn = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("ChatVerticalColumn"));
ChatBoxFrame.SetContent(ChatColumn);

UHorizontalBox ChannelTabs = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("ChannelTabBar"));
UVerticalBoxSlot TabsSlot = ChatColumn.AddChildToVerticalBox(ChannelTabs);
TabsSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));

TArray<FString> Channels;
Channels.Add("All");
Channels.Add("Party");
Channels.Add("Guild");
Channels.Add("Whisper");

FJsonArray TabNames;
for (int32 Idx = 0; Idx < Channels.Num(); ++Idx)
{
	UButton TabBtn = Tree.ConstructWidget<UButton>(UButton::StaticClass(), FName(FString::Format("Btn_Channel_{}", Channels[Idx])));
	TabBtn.bIsVariable = true;
	UTextBlock TabLbl = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_Channel_{}", Channels[Idx])));
	TabLbl.SetText(FText::FromString(Channels[Idx]));
	TabBtn.SetContent(TabLbl);
	UHorizontalBoxSlot TabSlot = ChannelTabs.AddChildToHorizontalBox(TabBtn);
	TabSlot.SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
	TabNames.AddString(TabBtn.GetName());
}

UScrollBox MessageScroll = Tree.ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), FName("ChatMessageScrollBox"));
MessageScroll.bIsVariable = true;
UVerticalBoxSlot ScrollSlot = ChatColumn.AddChildToVerticalBox(MessageScroll);
ScrollSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));
ScrollSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));

UHorizontalBox InputBar = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("ChatInputBar"));
ChatColumn.AddChildToVerticalBox(InputBar);

UTextBlock ActiveChannelPrefix = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_ActiveChannelPrefix"));
ActiveChannelPrefix.SetText(FText::FromString("[All]"));
ActiveChannelPrefix.bIsVariable = true;
UHorizontalBoxSlot PrefixSlot = InputBar.AddChildToHorizontalBox(ActiveChannelPrefix);
PrefixSlot.SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
PrefixSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);

UEditableTextBox ChatInput = Tree.ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), FName("EditTxt_ChatInput"));
ChatInput.SetHintText(FText::FromString("Press Enter to send message..."));
ChatInput.bIsVariable = true;
UHorizontalBoxSlot InputSlot = InputBar.AddChildToHorizontalBox(ChatInput);
InputSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("channelTabCount", TabNames.Num());
Report.SetArrayField("channelTabs", TabNames);
Report.SetBoolField("hasEditableInput", true);

UE_LOGFMT(LogAngelscript, Log, "Scaffolded multiplayer chat panel {} with {} channel tabs.", WidgetBP.GetPathName(), TabNames.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
