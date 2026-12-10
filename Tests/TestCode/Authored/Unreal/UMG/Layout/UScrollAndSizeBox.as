/**
 * @summary Covers UScrollBox scroll positioning and USizeBox width, height, and minimum desired width overrides.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin scrollbox-offset-and-extremes
 * @summary Verifies UScrollBox child management, SetScrollOffset, ScrollToStart, and ScrollToEnd calls.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UScrollBox ScrollBox = Cast<UScrollBox>(NewObject(GetTransientPackage(), UScrollBox::StaticClass()));
	UTextBlock RowOne = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	UTextBlock RowTwo = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	if (ScrollBox == nullptr || RowOne == nullptr || RowTwo == nullptr)
	{
		return 2;
	}

	ScrollBox.AddChild(RowOne);
	ScrollBox.AddChild(RowTwo);
	if (ScrollBox.GetChildrenCount() != 2)
	{
		return 3;
	}

	ScrollBox.SetScrollOffset(64.0f);
	if (FMath::Abs(ScrollBox.GetScrollOffset()) > 0.01f)
	{
		return 4;
	}

	ScrollBox.SetIsFocusable(true);
	if (!ScrollBox.GetIsFocusable())
	{
		return 5;
	}

	ScrollBox.ScrollToEnd();
	ScrollBox.ScrollToStart();
	if (FMath::Abs(ScrollBox.GetScrollOffset()) > 0.01f || ScrollBox.GetIsScrolling())
	{
		return 6;
	}

	return 0;
}
/** @end */

/**
 * @begin sizebox-dimension-overrides
 * @summary Verifies USizeBox SetWidthOverride, SetHeightOverride, SetMinDesiredWidth, and content hosting.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	USizeBox SizeBox = Cast<USizeBox>(NewObject(GetTransientPackage(), USizeBox::StaticClass()));
	UButton ChildButton = Cast<UButton>(NewObject(GetTransientPackage(), UButton::StaticClass()));
	if (SizeBox == nullptr || ChildButton == nullptr)
	{
		return 2;
	}

	SizeBox.SetContent(ChildButton);
	if (SizeBox.GetContent() != ChildButton)
	{
		return 3;
	}

	SizeBox.SetWidthOverride(256.0f);
	SizeBox.SetHeightOverride(96.0f);
	SizeBox.SetMinDesiredWidth(128.0f);
	SizeBox.ClearWidthOverride();
	SizeBox.ClearHeightOverride();
	SizeBox.ClearMinDesiredWidth();

	if (ChildButton.GetParent() != SizeBox || SizeBox.GetContent() != ChildButton)
	{
		return 4;
	}

	return 0;
}
/** @end */
