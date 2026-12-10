/**
 * @summary Covers UGridPanel/UGridSlot, UUniformGridPanel/UUniformGridSlot, and UWrapBox/UWrapBoxSlot layout APIs.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin grid-panel-and-grid-slot
 * @summary Verifies UGridPanel AddChildToGrid, column/row fill ratios, and UGridSlot row, column, span, layer, and nudge setters.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UGridPanel Grid = Cast<UGridPanel>(NewObject(GetTransientPackage(), UGridPanel::StaticClass()));
	UTextBlock CellWidget = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	if (Grid == nullptr || CellWidget == nullptr)
	{
		return 2;
	}

	UGridSlot Slot = Grid.AddChildToGrid(CellWidget, 1, 2);
	if (Slot == nullptr)
	{
		return 3;
	}

	Grid.SetColumnFill(0, 1.0f);
	Grid.SetColumnFill(1, 2.0f);
	Grid.SetRowFill(0, 0.5f);
	Grid.SetRowFill(1, 1.5f);

	Slot.SetRow(2);
	Slot.SetColumn(3);
	Slot.SetRowSpan(2);
	Slot.SetColumnSpan(3);
	Slot.SetLayer(4);
	Slot.SetNudge(FVector2D(5.0, -3.0));
	Slot.SetPadding(FMargin(2.0f, 4.0f, 6.0f, 8.0f));
	Slot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
	Slot.SetVerticalAlignment(EVerticalAlignment::VAlign_Bottom);

	if (Slot.GetContent() != CellWidget)
	{
		return 4;
	}
	if (CellWidget.GetParent() != Grid || Grid.GetChildAt(0) != CellWidget)
	{
		return 5;
	}

	Grid.ClearFill();
	if (Grid.GetChildrenCount() != 1)
	{
		return 6;
	}

	return 0;
}
/** @end */

/**
 * @begin uniform-grid-panel-and-slot
 * @summary Verifies UUniformGridPanel slot padding, min desired dimensions, and UUniformGridSlot placement and alignment.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UUniformGridPanel UniformGrid = Cast<UUniformGridPanel>(NewObject(GetTransientPackage(), UUniformGridPanel::StaticClass()));
	UButton TileButton = Cast<UButton>(NewObject(GetTransientPackage(), UButton::StaticClass()));
	if (UniformGrid == nullptr || TileButton == nullptr)
	{
		return 2;
	}

	UniformGrid.SetSlotPadding(FMargin(6.0f, 6.0f, 6.0f, 6.0f));
	UniformGrid.SetMinDesiredSlotWidth(64.0f);
	UniformGrid.SetMinDesiredSlotHeight(48.0f);

	UUniformGridSlot Slot = UniformGrid.AddChildToUniformGrid(TileButton, 0, 1);
	if (Slot == nullptr)
	{
		return 3;
	}

	Slot.SetRow(1);
	Slot.SetColumn(2);
	Slot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
	Slot.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);

	if (Slot.GetContent() != TileButton)
	{
		return 4;
	}
	if (TileButton.GetParent() != UniformGrid || UniformGrid.GetChildAt(0) != TileButton)
	{
		return 5;
	}
	if (UniformGrid.GetChildrenCount() != 1)
	{
		return 6;
	}

	return 0;
}
/** @end */

/**
 * @begin wrap-box-and-wrap-slot
 * @summary Verifies UWrapBox inner slot padding and UWrapBoxSlot fill empty space, fill span, alignment, and forced new line.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UWrapBox WrapBox = Cast<UWrapBox>(NewObject(GetTransientPackage(), UWrapBox::StaticClass()));
	UTextBlock ChipOne = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	UTextBlock ChipTwo = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	if (WrapBox == nullptr || ChipOne == nullptr || ChipTwo == nullptr)
	{
		return 2;
	}

	WrapBox.SetInnerSlotPadding(FVector2D(10.0, 8.0));
	WrapBox.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Left);

	UWrapBoxSlot SlotOne = WrapBox.AddChildToWrapBox(ChipOne);
	UWrapBoxSlot SlotTwo = WrapBox.AddChildToWrapBox(ChipTwo);
	if (SlotOne == nullptr || SlotTwo == nullptr)
	{
		return 3;
	}

	SlotOne.SetPadding(FMargin(4.0f, 2.0f, 4.0f, 2.0f));
	SlotOne.SetFillEmptySpace(true);
	SlotOne.SetFillSpanWhenLessThan(120.0f);
	SlotOne.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
	SlotOne.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);
	SlotTwo.SetNewLine(true);

	if (SlotOne.GetContent() != ChipOne || SlotTwo.GetContent() != ChipTwo)
	{
		return 4;
	}
	if (!SlotOne.bFillEmptySpace)
	{
		return 5;
	}
	if (!SlotTwo.bForceNewLine || WrapBox.GetChildrenCount() != 2)
	{
		return 6;
	}

	return 0;
}
/** @end */
