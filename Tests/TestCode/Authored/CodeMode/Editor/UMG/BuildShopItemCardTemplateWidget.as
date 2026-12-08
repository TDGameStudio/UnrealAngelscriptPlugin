/**
 * @version v1
 * @summary Builds a reusable store item card template WidgetBlueprint with fixed dimensions, rarity border, thumbnail image, price row, and Buy button.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * build-shop-item-card-template-widget
 */
/**
 * @begin build-shop-item-card-template-widget
 * @summary Scaffolds WBP_Shop_ItemCard with a 260x340 USizeBox root, rarity accent border, item thumbnail, currency icon and price text, and interactive Purchase button.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/Store";
FString AssetName = "WBP_Shop_ItemCard";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create shop card WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
USizeBox CardSize = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName("CardRootSizeBox"));
CardSize.SetWidthOverride(260.0f);
CardSize.SetHeightOverride(340.0f);
Tree.RootWidget = CardSize;

UBorder RarityFrame = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("Border_RarityFrame"));
RarityFrame.SetBrushColor(FLinearColor(0.14f, 0.16f, 0.22f, 0.96f));
RarityFrame.SetPadding(FMargin(14.0f, 14.0f, 14.0f, 14.0f));
RarityFrame.bIsVariable = true;
CardSize.SetContent(RarityFrame);

UVerticalBox CardStack = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("CardVerticalStack"));
RarityFrame.SetContent(CardStack);

UTextBlock BadgeText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_DiscountBadge"));
BadgeText.SetText(FText::FromString("FEATURED"));
BadgeText.bIsVariable = true;
UVerticalBoxSlot BadgeSlot = CardStack.AddChildToVerticalBox(BadgeText);
BadgeSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Right);

USizeBox ThumbBox = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName("ThumbnailSizeBox"));
ThumbBox.SetHeightOverride(164.0f);
UVerticalBoxSlot ThumbSlot = CardStack.AddChildToVerticalBox(ThumbBox);
ThumbSlot.SetPadding(FMargin(0.0f, 8.0f, 0.0f, 10.0f));

UImage ItemThumb = Tree.ConstructWidget<UImage>(UImage::StaticClass(), FName("Img_ItemThumbnail"));
ItemThumb.bIsVariable = true;
ThumbBox.SetContent(ItemThumb);

UTextBlock TitleText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_ItemName"));
TitleText.SetText(FText::FromString("Obsidian Blade"));
TitleText.bIsVariable = true;
UVerticalBoxSlot TitleSlot = CardStack.AddChildToVerticalBox(TitleText);
TitleSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));

UHorizontalBox PriceRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("PriceRow"));
UVerticalBoxSlot PriceSlot = CardStack.AddChildToVerticalBox(PriceRow);
PriceSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));

USizeBox CoinSize = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName("CoinIconSize"));
CoinSize.SetWidthOverride(22.0f);
CoinSize.SetHeightOverride(22.0f);
UImage CoinIcon = Tree.ConstructWidget<UImage>(UImage::StaticClass(), FName("Img_CurrencyIcon"));
CoinIcon.bIsVariable = true;
CoinSize.SetContent(CoinIcon);
UHorizontalBoxSlot CoinSlot = PriceRow.AddChildToHorizontalBox(CoinSize);
CoinSlot.SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));

UTextBlock PriceText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_ItemPrice"));
PriceText.SetText(FText::FromString("1,250"));
PriceText.bIsVariable = true;
PriceRow.AddChildToHorizontalBox(PriceText);

UButton BuyButton = Tree.ConstructWidget<UButton>(UButton::StaticClass(), FName("Btn_PurchaseItem"));
BuyButton.bIsVariable = true;
UTextBlock BuyLabel = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_PurchaseLabel"));
BuyLabel.SetText(FText::FromString("Buy Now"));
BuyButton.SetContent(BuyLabel);
UVerticalBoxSlot BuySlot = CardStack.AddChildToVerticalBox(BuyButton);
BuySlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("cardWidth", 260);
Report.SetNumberField("cardHeight", 340);
Report.SetBoolField("hasPurchaseButton", true);

UE_LOGFMT(LogAngelscript, Log, "Built reusable shop item card template at {}.", WidgetBP.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
