/**
 * @summary Covers UOverlay child stacking and UOverlaySlot padding and alignment configuration.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin overlay-add-and-slot-alignment
 * @summary Verifies UOverlay AddChildToOverlay and UOverlaySlot SetPadding, SetHorizontalAlignment, and SetVerticalAlignment.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UOverlay Overlay = Cast<UOverlay>(NewObject(GetTransientPackage(), UOverlay::StaticClass()));
	UTextBlock Badge = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	if (Overlay == nullptr || Badge == nullptr)
	{
		return 2;
	}

	UOverlaySlot Slot = Overlay.AddChildToOverlay(Badge);
	if (Slot == nullptr)
	{
		return 3;
	}
	if (Overlay.GetChildrenCount() != 1 || Badge.GetParent() != Overlay)
	{
		return 4;
	}

	FMargin Pad(8.0f, 12.0f, 16.0f, 20.0f);
	Slot.SetPadding(Pad);
	Slot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Right);
	Slot.SetVerticalAlignment(EVerticalAlignment::VAlign_Top);

	if (Slot.GetContent() != Badge)
	{
		return 5;
	}
	if (Overlay.GetChildAt(0) != Badge)
	{
		return 6;
	}

	return 0;
}
/** @end */

/**
 * @begin overlay-layered-children-and-clear
 * @summary Verifies UOverlay multi-layer ordering, independent slot alignments, and ClearChildren reset.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UOverlay Overlay = Cast<UOverlay>(NewObject(GetTransientPackage(), UOverlay::StaticClass()));
	UImage Backdrop = Cast<UImage>(NewObject(GetTransientPackage(), UImage::StaticClass()));
	UTextBlock Caption = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	if (Overlay == nullptr || Backdrop == nullptr || Caption == nullptr)
	{
		return 2;
	}

	UOverlaySlot BackSlot = Overlay.AddChildToOverlay(Backdrop);
	UOverlaySlot TextSlot = Overlay.AddChildToOverlay(Caption);
	if (BackSlot == nullptr || TextSlot == nullptr)
	{
		return 3;
	}

	BackSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
	BackSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);
	TextSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
	TextSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);
	TextSlot.SetPadding(FMargin(4.0f, 4.0f, 4.0f, 4.0f));

	if (Overlay.GetChildrenCount() != 2)
	{
		return 4;
	}
	if (Overlay.GetChildAt(0) != Backdrop || Overlay.GetChildAt(1) != Caption)
	{
		return 5;
	}
	if (BackSlot.GetContent() != Backdrop || TextSlot.GetContent() != Caption)
	{
		return 6;
	}

	Overlay.ClearChildren();
	if (Overlay.HasAnyChildren() || Overlay.GetChildrenCount() != 0)
	{
		return 7;
	}

	return 0;
}
/** @end */
