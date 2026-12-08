/**
 * @version v1
 * @summary Builds an 8-slot action hotbar WidgetBlueprint with skill icons, cooldown progress overlays, keybind labels, and stack count badges.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * build-hotbar-skill-cooldown-slots-grid
 */
/**
 * @begin build-hotbar-skill-cooldown-slots-grid
 * @summary Creates WBP_HUD_SkillHotbar anchored at bottom-center with a UUniformGridPanel of eight interactive skill cells and exposes each cooldown widget as a variable.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/HUD";
FString AssetName = "WBP_HUD_SkillHotbar";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create hotbar WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UCanvasPanel RootCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), FName("RootCanvas"));
Tree.RootWidget = RootCanvas;

UBorder HotbarTray = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("HotbarTrayBorder"));
HotbarTray.SetBrushColor(FLinearColor(0.05f, 0.06f, 0.09f, 0.80f));
HotbarTray.SetPadding(FMargin(10.0f, 8.0f, 10.0f, 8.0f));

UCanvasPanelSlot TraySlot = RootCanvas.AddChildToCanvas(HotbarTray);
TraySlot.SetAnchors(FAnchors(0.5f, 1.0f, 0.5f, 1.0f));
TraySlot.SetAlignment(FVector2D(0.5f, 1.0f));
TraySlot.SetPosition(FVector2D(0.0f, -28.0f));
TraySlot.SetAutoSize(true);

UUniformGridPanel SlotGrid = Tree.ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), FName("SkillSlotGrid"));
SlotGrid.SetSlotPadding(FMargin(4.0f, 0.0f, 4.0f, 0.0f));
HotbarTray.SetContent(SlotGrid);

TArray<FString> KeyLabels;
KeyLabels.Add("1");
KeyLabels.Add("2");
KeyLabels.Add("3");
KeyLabels.Add("4");
KeyLabels.Add("Q");
KeyLabels.Add("E");
KeyLabels.Add("R");
KeyLabels.Add("F");

FJsonArray BuiltSlots;
for (int32 Col = 0; Col < KeyLabels.Num(); ++Col)
{
	USizeBox CellSize = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName(FString::Format("Size_Slot_{}", Col)));
	CellSize.SetWidthOverride(68.0f);
	CellSize.SetHeightOverride(68.0f);

	UOverlay CellOverlay = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass(), FName(FString::Format("Overlay_Slot_{}", Col)));
	CellSize.SetContent(CellOverlay);

	UImage SkillIcon = Tree.ConstructWidget<UImage>(UImage::StaticClass(), FName(FString::Format("Img_SkillIcon_{}", Col)));
	SkillIcon.bIsVariable = true;
	UOverlaySlot IconSlot = CellOverlay.AddChildToOverlay(SkillIcon);
	IconSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
	IconSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);

	UProgressBar CooldownSweep = Tree.ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), FName(FString::Format("PB_Cooldown_{}", Col)));
	CooldownSweep.SetFillColorAndOpacity(FLinearColor(0.02f, 0.02f, 0.04f, 0.68f));
	CooldownSweep.SetPercent(0.0f);
	CooldownSweep.bIsVariable = true;
	UOverlaySlot SweepSlot = CellOverlay.AddChildToOverlay(CooldownSweep);
	SweepSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
	SweepSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);

	UTextBlock KeybindText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_Key_{}", Col)));
	KeybindText.SetText(FText::FromString(KeyLabels[Col]));
	UOverlaySlot KeySlot = CellOverlay.AddChildToOverlay(KeybindText);
	KeySlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Left);
	KeySlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Top);
	KeySlot.SetPadding(FMargin(4.0f, 2.0f, 0.0f, 0.0f));

	UTextBlock StackText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_Charges_{}", Col)));
	StackText.SetText(FText::FromString(""));
	StackText.bIsVariable = true;
	UOverlaySlot StackSlot = CellOverlay.AddChildToOverlay(StackText);
	StackSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Right);
	StackSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Bottom);
	StackSlot.SetPadding(FMargin(0.0f, 0.0f, 4.0f, 2.0f));

	SlotGrid.AddChildToUniformGrid(CellSize, 0, Col);

	FJsonObject SlotEntry;
	SlotEntry.SetNumberField("column", Col);
	SlotEntry.SetStringField("keybind", KeyLabels[Col]);
	SlotEntry.SetStringField("cooldownWidget", CooldownSweep.GetName());
	BuiltSlots.AddObject(SlotEntry);
}

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("slotCount", BuiltSlots.Num());
Report.SetArrayField("slots", BuiltSlots);

UE_LOGFMT(LogAngelscript, Log, "Built {}-slot skill hotbar widget at {}.", BuiltSlots.Num(), WidgetBP.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
