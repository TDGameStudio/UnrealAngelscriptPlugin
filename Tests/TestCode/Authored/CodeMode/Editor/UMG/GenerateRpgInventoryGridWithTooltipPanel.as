/**
 * @version v1
 * @summary Generates a split-pane RPG inventory WidgetBlueprint with category filter tabs, a scrollable item grid, and a right-hand item tooltip inspector.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * generate-rpg-inventory-grid-with-tooltip-panel
 */
/**
 * @begin generate-rpg-inventory-grid-with-tooltip-panel
 * @summary Constructs WBP_Menu_RpgInventory containing category filter buttons, a 6x5 UScrollBox item UniformGridPanel, and a detailed tooltip border panel.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/Menus";
FString AssetName = "WBP_Menu_RpgInventory";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create inventory WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UCanvasPanel RootCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), FName("RootCanvas"));
Tree.RootWidget = RootCanvas;

UBorder MainWindow = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("InventoryWindowBorder"));
MainWindow.SetBrushColor(FLinearColor(0.06f, 0.07f, 0.10f, 0.92f));
MainWindow.SetPadding(FMargin(24.0f, 20.0f, 24.0f, 20.0f));

UCanvasPanelSlot WindowSlot = RootCanvas.AddChildToCanvas(MainWindow);
WindowSlot.SetAnchors(FAnchors(0.1f, 0.1f, 0.9f, 0.9f));
WindowSlot.SetOffsets(FMargin(0.0f, 0.0f, 0.0f, 0.0f));

UHorizontalBox SplitLayout = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("SplitPaneBox"));
MainWindow.SetContent(SplitLayout);

// Left pane: filters + scrollable inventory grid
UVerticalBox LeftPane = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("InventoryGridPane"));
UHorizontalBoxSlot LeftSlot = SplitLayout.AddChildToHorizontalBox(LeftPane);
LeftSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));
LeftSlot.SetPadding(FMargin(0.0f, 0.0f, 20.0f, 0.0f));

UHorizontalBox FilterRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("CategoryFilterRow"));
LeftPane.AddChildToVerticalBox(FilterRow);

TArray<FString> Categories;
Categories.Add("All");
Categories.Add("Weapons");
Categories.Add("Armor");
Categories.Add("Consumables");
Categories.Add("Quest");

for (int32 CatIdx = 0; CatIdx < Categories.Num(); ++CatIdx)
{
	UButton FilterBtn = Tree.ConstructWidget<UButton>(UButton::StaticClass(), FName(FString::Format("Btn_Filter_{}", Categories[CatIdx])));
	FilterBtn.bIsVariable = true;
	UTextBlock CatLabel = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_Filter_{}", Categories[CatIdx])));
	CatLabel.SetText(FText::FromString(Categories[CatIdx]));
	FilterBtn.SetContent(CatLabel);

	UHorizontalBoxSlot BtnSlot = FilterRow.AddChildToHorizontalBox(FilterBtn);
	BtnSlot.SetPadding(FMargin(0.0f, 0.0f, 8.0f, 10.0f));
}

UScrollBox GridScroll = Tree.ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), FName("InventoryScrollBox"));
UVerticalBoxSlot ScrollSlot = LeftPane.AddChildToVerticalBox(GridScroll);
ScrollSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));

UUniformGridPanel ItemGrid = Tree.ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), FName("InventoryItemGrid"));
ItemGrid.SetSlotPadding(FMargin(4.0f, 4.0f, 4.0f, 4.0f));
ItemGrid.bIsVariable = true;
GridScroll.AddChild(ItemGrid);

int32 Rows = 5;
int32 Columns = 6;
for (int32 Row = 0; Row < Rows; ++Row)
{
	for (int32 Col = 0; Col < Columns; ++Col)
	{
		UBorder CellBorder = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName(FString::Format("SlotBorder_{}_{}", Row, Col)));
		CellBorder.SetBrushColor(FLinearColor(0.12f, 0.14f, 0.18f, 0.85f));
		ItemGrid.AddChildToUniformGrid(CellBorder, Row, Col);
	}
}

// Right pane: item tooltip inspector
USizeBox TooltipWidthBox = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName("TooltipSizeBox"));
TooltipWidthBox.SetWidthOverride(380.0f);
SplitLayout.AddChildToHorizontalBox(TooltipWidthBox);

UBorder TooltipPanel = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("ItemTooltipPanel"));
TooltipPanel.SetBrushColor(FLinearColor(0.09f, 0.10f, 0.14f, 0.96f));
TooltipPanel.SetPadding(FMargin(16.0f, 16.0f, 16.0f, 16.0f));
TooltipPanel.bIsVariable = true;
TooltipWidthBox.SetContent(TooltipPanel);

UVerticalBox TooltipContent = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("TooltipContentBox"));
TooltipPanel.SetContent(TooltipContent);

UTextBlock ItemTitle = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_TooltipItemTitle"));
ItemTitle.SetText(FText::FromString("Select an item"));
ItemTitle.bIsVariable = true;
TooltipContent.AddChildToVerticalBox(ItemTitle);

UTextBlock RarityText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_TooltipRarity"));
RarityText.SetText(FText::FromString("Common"));
RarityText.bIsVariable = true;
TooltipContent.AddChildToVerticalBox(RarityText);

UVerticalBox StatsList = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("TooltipStatsList"));
StatsList.bIsVariable = true;
TooltipContent.AddChildToVerticalBox(StatsList);

UTextBlock LoreDesc = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_TooltipDescription"));
LoreDesc.SetAutoWrapText(true);
LoreDesc.bIsVariable = true;
TooltipContent.AddChildToVerticalBox(LoreDesc);

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("gridSlotCount", Rows * Columns);
Report.SetNumberField("filterCategoryCount", Categories.Num());
Report.SetBoolField("hasTooltipPanel", true);

UE_LOGFMT(LogAngelscript, Log, "Generated RPG inventory widget {} with {} grid cells and tooltip inspector.", WidgetBP.GetPathName(), Rows * Columns);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
