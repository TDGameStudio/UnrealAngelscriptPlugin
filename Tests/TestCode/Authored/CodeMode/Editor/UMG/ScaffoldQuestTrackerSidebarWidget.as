/**
 * @version v1
 * @summary Scaffolds a right-aligned quest tracker sidebar WidgetBlueprint with active quest title, objective checklist rows, and distance indicators.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * scaffold-quest-tracker-sidebar-widget
 */
/**
 * @begin scaffold-quest-tracker-sidebar-widget
 * @summary Creates WBP_HUD_QuestTracker anchored to the mid-right viewport edge with a translucent panel, quest header, and four structured objective rows.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/HUD";
FString AssetName = "WBP_HUD_QuestTracker";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create quest tracker WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UCanvasPanel RootCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), FName("RootCanvas"));
Tree.RootWidget = RootCanvas;

UBorder TrackerPanel = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("QuestTrackerPanel"));
TrackerPanel.SetBrushColor(FLinearColor(0.03f, 0.04f, 0.06f, 0.62f));
TrackerPanel.SetPadding(FMargin(16.0f, 12.0f, 16.0f, 12.0f));
TrackerPanel.SetVisibility(ESlateVisibility::HitTestInvisible);

UCanvasPanelSlot TrackerSlot = RootCanvas.AddChildToCanvas(TrackerPanel);
TrackerSlot.SetAnchors(FAnchors(1.0f, 0.35f, 1.0f, 0.35f));
TrackerSlot.SetAlignment(FVector2D(1.0f, 0.0f));
TrackerSlot.SetPosition(FVector2D(-28.0f, 0.0f));
TrackerSlot.SetSize(FVector2D(340.0f, 220.0f));

UVerticalBox TrackerStack = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("QuestTrackerStack"));
TrackerPanel.SetContent(TrackerStack);

UTextBlock QuestCategory = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_QuestCategory"));
QuestCategory.SetText(FText::FromString("MAIN QUEST"));
QuestCategory.bIsVariable = true;
TrackerStack.AddChildToVerticalBox(QuestCategory);

UTextBlock QuestTitle = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_ActiveQuestTitle"));
QuestTitle.SetText(FText::FromString("Rekindle the Astral Beacon"));
QuestTitle.bIsVariable = true;
UVerticalBoxSlot TitleSlot = TrackerStack.AddChildToVerticalBox(QuestTitle);
TitleSlot.SetPadding(FMargin(0.0f, 2.0f, 0.0f, 10.0f));

UVerticalBox ObjectivesBox = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("ObjectivesListBox"));
ObjectivesBox.bIsVariable = true;
TrackerStack.AddChildToVerticalBox(ObjectivesBox);

TArray<FString> PlaceholderObjectives;
PlaceholderObjectives.Add("Reach the northern watchtower");
PlaceholderObjectives.Add("Recover the prism core (0/1)");
PlaceholderObjectives.Add("Align the relay mirrors (0/3)");

FJsonArray ObjectiveWidgets;
for (int32 Idx = 0; Idx < PlaceholderObjectives.Num(); ++Idx)
{
	UHorizontalBox ObjRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName(FString::Format("Row_Objective_{}", Idx)));
	ObjRow.bIsVariable = true;

	UImage StatusBullet = Tree.ConstructWidget<UImage>(UImage::StaticClass(), FName(FString::Format("Img_ObjState_{}", Idx)));
	StatusBullet.bIsVariable = true;
	UHorizontalBoxSlot BulletSlot = ObjRow.AddChildToHorizontalBox(StatusBullet);
	BulletSlot.SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));

	UTextBlock ObjDesc = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_ObjDesc_{}", Idx)));
	ObjDesc.SetText(FText::FromString(PlaceholderObjectives[Idx]));
	ObjDesc.SetAutoWrapText(true);
	ObjDesc.bIsVariable = true;
	UHorizontalBoxSlot DescSlot = ObjRow.AddChildToHorizontalBox(ObjDesc);
	DescSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UTextBlock DistText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_ObjDist_{}", Idx)));
	DistText.SetText(FText::FromString("140m"));
	DistText.bIsVariable = true;
	ObjRow.AddChildToHorizontalBox(DistText);

	UVerticalBoxSlot RowSlot = ObjectivesBox.AddChildToVerticalBox(ObjRow);
	RowSlot.SetPadding(FMargin(0.0f, 3.0f, 0.0f, 3.0f));
	ObjectiveWidgets.AddString(ObjRow.GetName());
}

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("objectiveRowCount", ObjectiveWidgets.Num());
Report.SetArrayField("objectiveRows", ObjectiveWidgets);

UE_LOGFMT(LogAngelscript, Log, "Scaffolded quest tracker sidebar widget {} with {} objective rows.", WidgetBP.GetPathName(), ObjectiveWidgets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
