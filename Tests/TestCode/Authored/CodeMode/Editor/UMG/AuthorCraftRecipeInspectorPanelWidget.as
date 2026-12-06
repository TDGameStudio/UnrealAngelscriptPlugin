/**
 * @version v1
 * @summary Authors a crafting workbench WidgetBlueprint with a scrollable recipe browser, ingredient requirement list, quantity SpinBox, and craft progress bar.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * author-craft-recipe-inspector-panel-widget
 */
/**
 * @begin author-craft-recipe-inspector-panel-widget
 * @summary Builds WBP_Menu_CraftingWorkbench with a left recipe UScrollBox, right ingredient checklist, USpinBox batch quantity control, and Craft UButton.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/Menus";
FString AssetName = "WBP_Menu_CraftingWorkbench";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(f"Failed to create crafting workbench WidgetBlueprint at {TargetFolder}/{AssetName}.");
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UBorder RootFrame = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), n"WorkbenchFrame");
RootFrame.SetBrushColor(FLinearColor(0.06f, 0.05f, 0.05f, 0.94f));
RootFrame.SetPadding(FMargin(28.0f, 24.0f, 28.0f, 24.0f));
Tree.RootWidget = RootFrame;

UHorizontalBox SplitRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), n"WorkbenchSplitRow");
RootFrame.SetContent(SplitRow);

// Left: Recipe list browser
USizeBox RecipeListSize = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), n"RecipeBrowserSize");
RecipeListSize.SetWidthOverride(360.0f);
UHorizontalBoxSlot LeftSlot = SplitRow.AddChildToHorizontalBox(RecipeListSize);
LeftSlot.SetPadding(FMargin(0.0f, 0.0f, 24.0f, 0.0f));

UScrollBox RecipeScroll = Tree.ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), n"RecipeListScrollBox");
RecipeScroll.bIsVariable = true;
RecipeListSize.SetContent(RecipeScroll);

// Right: Selected recipe inspector
UVerticalBox InspectorCol = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), n"RecipeInspectorColumn");
UHorizontalBoxSlot RightSlot = SplitRow.AddChildToHorizontalBox(InspectorCol);
RightSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));

UTextBlock SelectedRecipeTitle = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), n"Txt_SelectedRecipeName");
SelectedRecipeTitle.SetText(FText::FromString("Tempered Steel Greatsword"));
SelectedRecipeTitle.bIsVariable = true;
UVerticalBoxSlot TitleSlot = InspectorCol.AddChildToVerticalBox(SelectedRecipeTitle);
TitleSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));

UVerticalBox IngredientsBox = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), n"IngredientsRequirementList");
IngredientsBox.bIsVariable = true;
UVerticalBoxSlot IngSlot = InspectorCol.AddChildToVerticalBox(IngredientsBox);
IngSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));

for (int32 Idx = 0; Idx < 3; ++Idx)
{
	UTextBlock IngRow = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(f"Txt_Ingredient_{Idx}"));
	IngRow.SetText(FText::FromString(f"Material Slot {Idx + 1}: 0 / 4"));
	IngRow.bIsVariable = true;
	IngredientsBox.AddChildToVerticalBox(IngRow);
}

UHorizontalBox CraftControlRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), n"CraftActionRow");
UVerticalBoxSlot ControlSlot = InspectorCol.AddChildToVerticalBox(CraftControlRow);
ControlSlot.SetPadding(FMargin(0.0f, 12.0f, 0.0f, 10.0f));

USpinBox QuantitySpin = Tree.ConstructWidget<USpinBox>(USpinBox::StaticClass(), n"Spin_CraftQuantity");
QuantitySpin.SetMinValue(1.0f);
QuantitySpin.SetMaxValue(99.0f);
QuantitySpin.SetValue(1.0f);
QuantitySpin.bIsVariable = true;
UHorizontalBoxSlot SpinSlot = CraftControlRow.AddChildToHorizontalBox(QuantitySpin);
SpinSlot.SetPadding(FMargin(0.0f, 0.0f, 16.0f, 0.0f));

UButton CraftBtn = Tree.ConstructWidget<UButton>(UButton::StaticClass(), n"Btn_StartCraft");
CraftBtn.bIsVariable = true;
UTextBlock CraftLabel = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), n"Txt_CraftButtonLabel");
CraftLabel.SetText(FText::FromString("Craft Item"));
CraftBtn.SetContent(CraftLabel);
UHorizontalBoxSlot CraftBtnSlot = CraftControlRow.AddChildToHorizontalBox(CraftBtn);
CraftBtnSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));

UProgressBar CraftProgress = Tree.ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), n"PB_CraftProgress");
CraftProgress.SetPercent(0.0f);
CraftProgress.SetFillColorAndOpacity(FLinearColor(0.92f, 0.56f, 0.14f, 1.0f));
CraftProgress.bIsVariable = true;
InspectorCol.AddChildToVerticalBox(CraftProgress);

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("ingredientPlaceholderSlots", 3);
Report.SetBoolField("hasBatchQuantitySpinBox", true);
Report.SetBoolField("hasCraftProgressBar", true);

Log(f"Authored crafting workbench inspector panel at {WidgetBP.GetPathName()}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
