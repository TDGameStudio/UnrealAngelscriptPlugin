/**
 * @version v1
 * @summary Scaffolds an RPG character stats sheet WidgetBlueprint with a 3D paper-doll preview slot, equipment sockets, primary attributes, and resistances.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * scaffold-character-stats-sheet-widget
 */
/**
 * @begin scaffold-character-stats-sheet-widget
 * @summary Builds WBP_Menu_CharacterStats with a left character render-target doll, six gear slot borders, and a right attribute and resistance panel.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/Menus";
FString AssetName = "WBP_Menu_CharacterStats";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create character stats WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UBorder SheetBackdrop = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("CharacterSheetBackdrop"));
SheetBackdrop.SetBrushColor(FLinearColor(0.05f, 0.06f, 0.08f, 0.94f));
SheetBackdrop.SetPadding(FMargin(32.0f, 24.0f, 32.0f, 24.0f));
Tree.RootWidget = SheetBackdrop;

UHorizontalBox MainSplit = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("CharacterSheetSplit"));
SheetBackdrop.SetContent(MainSplit);

// Left: Equipment doll + 3D preview viewport
UOverlay DollOverlay = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass(), FName("EquipmentDollOverlay"));
UHorizontalBoxSlot DollSlot = MainSplit.AddChildToHorizontalBox(DollOverlay);
DollSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));
DollSlot.SetPadding(FMargin(0.0f, 0.0f, 24.0f, 0.0f));

UImage CharacterRenderTarget = Tree.ConstructWidget<UImage>(UImage::StaticClass(), FName("Img_Character3DPreview"));
CharacterRenderTarget.bIsVariable = true;
UOverlaySlot PreviewSlot = DollOverlay.AddChildToOverlay(CharacterRenderTarget);
PreviewSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
PreviewSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);

UCanvasPanel GearSlotCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), FName("GearSlotCanvas"));
UOverlaySlot CanvasOverlaySlot = DollOverlay.AddChildToOverlay(GearSlotCanvas);
CanvasOverlaySlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
CanvasOverlaySlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);

TArray<FString> GearSlots;
GearSlots.Add("Head");
GearSlots.Add("Chest");
GearSlots.Add("Hands");
GearSlots.Add("Legs");
GearSlots.Add("MainHand");
GearSlots.Add("OffHand");

for (int32 GIdx = 0; GIdx < GearSlots.Num(); ++GIdx)
{
	bool bRightSide = GIdx >= 3;
	int32 RowIdx = GIdx % 3;
	UBorder GearBorder = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName(FString::Format("EquipSlot_{}", GearSlots[GIdx])));
	GearBorder.SetBrushColor(FLinearColor(0.11f, 0.13f, 0.17f, 0.88f));
	GearBorder.bIsVariable = true;

	UCanvasPanelSlot GearPos = GearSlotCanvas.AddChildToCanvas(GearBorder);
	GearPos.SetAnchors(bRightSide ? FAnchors(1.0f, 0.0f, 1.0f, 0.0f) : FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
	GearPos.SetAlignment(FVector2D(bRightSide ? 1.0f : 0.0f, 0.0f));
	GearPos.SetPosition(FVector2D(bRightSide ? -16.0f : 16.0f, 28.0f + float(RowIdx) * 96.0f));
	GearPos.SetSize(FVector2D(76.0f, 76.0f));
}

// Right: Attributes & Derived Resistances
USizeBox StatsPaneSize = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName("StatsPaneSize"));
StatsPaneSize.SetWidthOverride(420.0f);
MainSplit.AddChildToHorizontalBox(StatsPaneSize);

UVerticalBox StatsStack = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("StatsColumn"));
StatsPaneSize.SetContent(StatsStack);

TArray<FString> Attributes;
Attributes.Add("Strength");
Attributes.Add("Dexterity");
Attributes.Add("Intelligence");
Attributes.Add("Vitality");
Attributes.Add("ArmorRating");
Attributes.Add("FireResistance");
Attributes.Add("FrostResistance");

UGridPanel AttrGrid = Tree.ConstructWidget<UGridPanel>(UGridPanel::StaticClass(), FName("PrimaryAttributesGrid"));
AttrGrid.SetColumnFill(0, 2.0f);
AttrGrid.SetColumnFill(1, 1.0f);
StatsStack.AddChildToVerticalBox(AttrGrid);

for (int32 AIdx = 0; AIdx < Attributes.Num(); ++AIdx)
{
	UTextBlock NameLbl = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Lbl_{}", Attributes[AIdx])));
	NameLbl.SetText(FText::FromString(Attributes[AIdx]));
	UGridSlot NameCell = AttrGrid.AddChildToGrid(NameLbl, AIdx, 0);
	NameCell.SetPadding(FMargin(4.0f, 6.0f, 4.0f, 6.0f));

	UTextBlock ValLbl = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Val_{}", Attributes[AIdx])));
	ValLbl.SetText(FText::FromString("10"));
	ValLbl.bIsVariable = true;
	UGridSlot ValCell = AttrGrid.AddChildToGrid(ValLbl, AIdx, 1);
	ValCell.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Right);
	ValCell.SetPadding(FMargin(4.0f, 6.0f, 4.0f, 6.0f));
}

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("equipmentSlotCount", GearSlots.Num());
Report.SetNumberField("attributeRowCount", Attributes.Num());

UE_LOGFMT(LogAngelscript, Log, "Scaffolded character stats sheet {} with {} gear slots and {} stat rows.", WidgetBP.GetPathName(), GearSlots.Num(), Attributes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
