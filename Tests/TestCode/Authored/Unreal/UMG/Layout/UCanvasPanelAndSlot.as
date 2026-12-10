/**
 * @summary Covers UCanvasPanel child addition and UCanvasPanelSlot position, size, and anchor configuration.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin canvas-panel-add-and-slot-geometry
 * @summary Verifies UCanvasPanel AddChildToCanvas and UCanvasPanelSlot SetPosition, SetSize, and SetAnchors.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UCanvasPanel Canvas = Cast<UCanvasPanel>(NewObject(GetTransientPackage(), UCanvasPanel::StaticClass()));
	UTextBlock Title = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	if (Canvas == nullptr || Title == nullptr)
	{
		return 2;
	}

	UCanvasPanelSlot Slot = Canvas.AddChildToCanvas(Title);
	if (Slot == nullptr)
	{
		return 3;
	}
	if (Canvas.GetChildrenCount() != 1 || Title.GetParent() != Canvas)
	{
		return 4;
	}

	Slot.SetPosition(FVector2D(120.0, 80.0));
	Slot.SetSize(FVector2D(320.0, 90.0));
	Slot.SetAnchors(FAnchors(0.25f, 0.25f, 0.75f, 0.75f));

	FVector2D ReadPos = Slot.GetPosition();
	FVector2D ReadSize = Slot.GetSize();
	FAnchors ReadAnchors = Slot.GetAnchors();

	if (FMath::Abs(ReadPos.X - 120.0) > 0.01 || FMath::Abs(ReadPos.Y - 80.0) > 0.01)
	{
		return 5;
	}
	if (FMath::Abs(ReadSize.X - 320.0) > 0.01 || FMath::Abs(ReadSize.Y - 90.0) > 0.01)
	{
		return 6;
	}
	if (FMath::Abs(ReadAnchors.Minimum.X - 0.25) > 0.01 || FMath::Abs(ReadAnchors.Maximum.Y - 0.75) > 0.01)
	{
		return 7;
	}

	return 0;
}
/** @end */

/**
 * @begin canvas-panel-multiple-children-and-zorder
 * @summary Verifies UCanvasPanel multi-child slot independence, ZOrder, alignment, and removal.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UCanvasPanel Canvas = Cast<UCanvasPanel>(NewObject(GetTransientPackage(), UCanvasPanel::StaticClass()));
	UImage Background = Cast<UImage>(NewObject(GetTransientPackage(), UImage::StaticClass()));
	UButton ActionButton = Cast<UButton>(NewObject(GetTransientPackage(), UButton::StaticClass()));
	if (Canvas == nullptr || Background == nullptr || ActionButton == nullptr)
	{
		return 2;
	}

	UCanvasPanelSlot BgSlot = Canvas.AddChildToCanvas(Background);
	UCanvasPanelSlot BtnSlot = Canvas.AddChildToCanvas(ActionButton);
	if (BgSlot == nullptr || BtnSlot == nullptr)
	{
		return 3;
	}

	BgSlot.SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	BgSlot.SetZOrder(0);
	BtnSlot.SetPosition(FVector2D(40.0, 60.0));
	BtnSlot.SetSize(FVector2D(180.0, 48.0));
	BtnSlot.SetAlignment(FVector2D(0.5, 0.5));
	BtnSlot.SetZOrder(5);

	if (Canvas.GetChildrenCount() != 2)
	{
		return 4;
	}
	if (BgSlot.GetZOrder() != 0 || BtnSlot.GetZOrder() != 5)
	{
		return 5;
	}
	if (FMath::Abs(BtnSlot.GetAlignment().X - 0.5) > 0.01 || FMath::Abs(BtnSlot.GetAlignment().Y - 0.5) > 0.01)
	{
		return 6;
	}

	if (!Canvas.RemoveChild(Background) || Canvas.GetChildrenCount() != 1)
	{
		return 7;
	}

	return 0;
}
/** @end */
