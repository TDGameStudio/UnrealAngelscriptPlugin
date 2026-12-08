/**
 * @version v1
 * @summary Authors a centered modal confirmation dialog WidgetBlueprint with full-screen BackgroundBlur scrim, message text, and OK/Cancel buttons.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * author-modal-confirmation-dialog-widget
 */
/**
 * @begin author-modal-confirmation-dialog-widget
 * @summary Creates WBP_Modal_ConfirmDialog with a blur backdrop, centered card container, title/body text blocks, and horizontally spaced Confirm/Cancel buttons.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/Modals";
FString AssetName = "WBP_Modal_ConfirmDialog";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create modal dialog WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UOverlay RootOverlay = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass(), FName("RootModalOverlay"));
Tree.RootWidget = RootOverlay;

UBackgroundBlur ScrimBlur = Tree.ConstructWidget<UBackgroundBlur>(UBackgroundBlur::StaticClass(), FName("ModalScrimBlur"));
ScrimBlur.SetBlurStrength(6.0f);
UOverlaySlot BlurSlot = RootOverlay.AddChildToOverlay(ScrimBlur);
BlurSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
BlurSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);

UBorder DimScrim = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("ModalDimScrim"));
DimScrim.SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f));
ScrimBlur.SetContent(DimScrim);

USizeBox DialogSize = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName("DialogCardSize"));
DialogSize.SetWidthOverride(520.0f);
DialogSize.SetMinDesiredHeight(240.0f);
UOverlaySlot CardSlot = RootOverlay.AddChildToOverlay(DialogSize);
CardSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
CardSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);

UBorder DialogCard = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("DialogCardBorder"));
DialogCard.SetBrushColor(FLinearColor(0.08f, 0.09f, 0.13f, 0.98f));
DialogCard.SetPadding(FMargin(28.0f, 24.0f, 28.0f, 24.0f));
DialogSize.SetContent(DialogCard);

UVerticalBox DialogBody = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("DialogBodyStack"));
DialogCard.SetContent(DialogBody);

UTextBlock HeaderText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_DialogTitle"));
HeaderText.SetText(FText::FromString("Confirm Action"));
HeaderText.bIsVariable = true;
UVerticalBoxSlot HeaderSlot = DialogBody.AddChildToVerticalBox(HeaderText);
HeaderSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));

UTextBlock BodyText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_DialogMessage"));
BodyText.SetText(FText::FromString("Are you sure you want to proceed? Unsaved changes will be lost."));
BodyText.SetAutoWrapText(true);
BodyText.bIsVariable = true;
UVerticalBoxSlot BodySlot = DialogBody.AddChildToVerticalBox(BodyText);
BodySlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));
BodySlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 24.0f));

UHorizontalBox ActionRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("DialogActionButtons"));
UVerticalBoxSlot ActionSlot = DialogBody.AddChildToVerticalBox(ActionRow);
ActionSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Right);

UButton CancelBtn = Tree.ConstructWidget<UButton>(UButton::StaticClass(), FName("Btn_Cancel"));
CancelBtn.bIsVariable = true;
UTextBlock CancelLabel = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_CancelLabel"));
CancelLabel.SetText(FText::FromString("Cancel"));
CancelBtn.SetContent(CancelLabel);
UHorizontalBoxSlot CancelSlot = ActionRow.AddChildToHorizontalBox(CancelBtn);
CancelSlot.SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));

UButton ConfirmBtn = Tree.ConstructWidget<UButton>(UButton::StaticClass(), FName("Btn_Confirm"));
ConfirmBtn.bIsVariable = true;
UTextBlock ConfirmLabel = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_ConfirmLabel"));
ConfirmLabel.SetText(FText::FromString("Confirm"));
ConfirmBtn.SetContent(ConfirmLabel);
ActionRow.AddChildToHorizontalBox(ConfirmBtn);

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("blurStrength", 6.0);
Report.SetNumberField("cardWidth", 520.0);
Report.SetBoolField("compiled", true);

UE_LOGFMT(LogAngelscript, Log, "Authored modal confirmation dialog widget at {}.", WidgetBP.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
