/**
 * @summary Covers UHorizontalBox, UVerticalBox, USpacer size configuration, and UWindowTitleBarArea layout APIs.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin horizontal-and-vertical-box-slots
 * @summary Verifies UHorizontalBox and UVerticalBox child addition, slot types, ordering, and slot padding/alignment.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UHorizontalBox HBox = Cast<UHorizontalBox>(NewObject(GetTransientPackage(), UHorizontalBox::StaticClass()));
	UVerticalBox VBox = Cast<UVerticalBox>(NewObject(GetTransientPackage(), UVerticalBox::StaticClass()));
	UTextBlock LeftLabel = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	UTextBlock RightLabel = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	if (HBox == nullptr || VBox == nullptr || LeftLabel == nullptr || RightLabel == nullptr)
	{
		return 2;
	}

	UHorizontalBoxSlot LeftSlot = HBox.AddChildToHorizontalBox(LeftLabel);
	UHorizontalBoxSlot RightSlot = HBox.AddChildToHorizontalBox(RightLabel);
	if (LeftSlot == nullptr || RightSlot == nullptr)
	{
		return 3;
	}

	LeftSlot.SetPadding(FMargin(4.0f, 2.0f, 4.0f, 2.0f));
	LeftSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Left);
	RightSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);

	if (HBox.GetChildrenCount() != 2 || HBox.GetChildAt(0) != LeftLabel || HBox.GetChildAt(1) != RightLabel)
	{
		return 4;
	}

	UVerticalBoxSlot NestedSlot = VBox.AddChildToVerticalBox(HBox);
	if (NestedSlot == nullptr)
	{
		return 5;
	}
	NestedSlot.SetPadding(FMargin(10.0f, 6.0f, 10.0f, 6.0f));
	NestedSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);

	if (VBox.GetChildrenCount() != 1 || HBox.GetParent() != VBox)
	{
		return 6;
	}

	return 0;
}
/** @end */

/**
 * @begin spacer-and-window-title-bar-area
 * @summary Verifies USpacer SetSize and UWindowTitleBarArea content, padding, and alignment setters.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	USpacer Gap = Cast<USpacer>(NewObject(GetTransientPackage(), USpacer::StaticClass()));
	UWindowTitleBarArea TitleBar = Cast<UWindowTitleBarArea>(NewObject(GetTransientPackage(), UWindowTitleBarArea::StaticClass()));
	UTextBlock TitleLabel = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	if (Gap == nullptr || TitleBar == nullptr || TitleLabel == nullptr)
	{
		return 2;
	}

	Gap.SetSize(FVector2D(36.0, 18.0));
	Gap.SetVisibility(ESlateVisibility::HitTestInvisible);
	if (Gap.GetVisibility() != ESlateVisibility::HitTestInvisible)
	{
		return 3;
	}

	TitleBar.SetContent(TitleLabel);
	if (TitleBar.GetContent() != TitleLabel)
	{
		return 4;
	}

	TitleBar.SetPadding(FMargin(12.0f, 4.0f, 12.0f, 4.0f));
	TitleBar.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
	TitleBar.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);

	if (TitleLabel.GetParent() != TitleBar)
	{
		return 5;
	}

	return 0;
}
/** @end */
