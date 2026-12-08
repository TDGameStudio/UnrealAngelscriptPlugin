/**
 * @version v1
 * @summary Generates a bottom-docked gamepad and keyboard action prompt legend bar WidgetBlueprint with paired input glyph icons and action labels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * generate-gamepad-prompt-legend-bar-widget
 */
/**
 * @begin generate-gamepad-prompt-legend-bar-widget
 * @summary Creates WBP_Common_ActionPromptBar with right-aligned horizontal glyph-plus-label pairs for Confirm, Back, Reset Defaults, and Filter.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/Common";
FString AssetName = "WBP_Common_ActionPromptBar";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create action prompt bar WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UBorder BarStrip = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("PromptBarBackdrop"));
BarStrip.SetBrushColor(FLinearColor(0.03f, 0.03f, 0.05f, 0.85f));
BarStrip.SetPadding(FMargin(32.0f, 10.0f, 32.0f, 10.0f));
Tree.RootWidget = BarStrip;

UHorizontalBox PromptRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("PromptLegendRow"));
BarStrip.SetContent(PromptRow);

USpacer LeftPush = Tree.ConstructWidget<USpacer>(USpacer::StaticClass(), FName("LeftFillSpacer"));
UHorizontalBoxSlot PushSlot = PromptRow.AddChildToHorizontalBox(LeftPush);
PushSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));

TArray<FString> ActionIds;
ActionIds.Add("Confirm");
ActionIds.Add("Back");
ActionIds.Add("ResetDefaults");
ActionIds.Add("ToggleFilter");

TArray<FString> DisplayLabels;
DisplayLabels.Add("Select");
DisplayLabels.Add("Back");
DisplayLabels.Add("Reset Defaults");
DisplayLabels.Add("Filter");

FJsonArray PromptItems;
for (int32 Index = 0; Index < ActionIds.Num(); ++Index)
{
	FString ActionId = ActionIds[Index];
	UHorizontalBox PairBox = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName(FString::Format("Prompt_{}", ActionId)));
	PairBox.bIsVariable = true;

	USizeBox GlyphSize = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName(FString::Format("GlyphSize_{}", ActionId)));
	GlyphSize.SetWidthOverride(28.0f);
	GlyphSize.SetHeightOverride(28.0f);

	UImage InputGlyph = Tree.ConstructWidget<UImage>(UImage::StaticClass(), FName(FString::Format("Img_Glyph_{}", ActionId)));
	InputGlyph.bIsVariable = true;
	GlyphSize.SetContent(InputGlyph);

	UHorizontalBoxSlot GlyphSlot = PairBox.AddChildToHorizontalBox(GlyphSize);
	GlyphSlot.SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
	GlyphSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);

	UTextBlock ActionLabel = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_Action_{}", ActionId)));
	ActionLabel.SetText(FText::FromString(DisplayLabels[Index]));
	ActionLabel.bIsVariable = true;
	UHorizontalBoxSlot LabelSlot = PairBox.AddChildToHorizontalBox(ActionLabel);
	LabelSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);

	UHorizontalBoxSlot PairSlot = PromptRow.AddChildToHorizontalBox(PairBox);
	PairSlot.SetPadding(FMargin(24.0f, 0.0f, 0.0f, 0.0f));

	FJsonObject Entry;
	Entry.SetStringField("actionId", ActionId);
	Entry.SetStringField("label", DisplayLabels[Index]);
	Entry.SetStringField("glyphWidget", InputGlyph.GetName());
	PromptItems.AddObject(Entry);
}

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("promptCount", PromptItems.Num());
Report.SetArrayField("prompts", PromptItems);

UE_LOGFMT(LogAngelscript, Log, "Generated gamepad action prompt legend bar {} with {} prompts.", WidgetBP.GetPathName(), PromptItems.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
