/**
 * @summary Covers UImage brush, texture, material, tint, desired size override, and UBorder brush, padding, and alignment APIs.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin image-brush-texture-and-material
 * @summary Verifies UImage texture brush, material brush, color opacity, tint, desired size override, and brush setter.
 * @topic Deferred
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UImage IconImage = Cast<UImage>(NewObject(GetTransientPackage(), UImage::StaticClass()));
	UTexture2D TransientTex = Cast<UTexture2D>(NewObject(GetTransientPackage(), UTexture2D::StaticClass()));
	UMaterial DefaultMat = Cast<UMaterial>(NewObject(GetTransientPackage(), UMaterial::StaticClass()));
	if (IconImage == nullptr || TransientTex == nullptr || DefaultMat == nullptr)
	{
		return 2;
	}

	IconImage.SetBrushFromTexture(TransientTex, false);
	IconImage.SetBrushFromMaterial(DefaultMat);

	FLinearColor OpacityColor(0.3f, 0.6f, 0.9f, 0.75f);
	IconImage.SetColorAndOpacity(OpacityColor);
	IconImage.SetBrushTintColor(FSlateColor(FLinearColor(1.0f, 0.5f, 0.25f, 1.0f)));
	IconImage.SetDesiredSizeOverride(FVector2D(128.0, 64.0));

	FSlateBrush CustomBrush(TransientTex, FVector2D(96.0, 48.0), FLinearColor::White);
	CustomBrush.DrawAs = ESlateBrushDrawType::Image;
	IconImage.SetBrush(CustomBrush);

	if (UWidgetBlueprintLibrary::GetBrushResourceAsTexture2D(CustomBrush) != TransientTex)
	{
		return 3;
	}
	if (FMath::Abs(CustomBrush.ImageSize.X - 96.0) > 0.01 || FMath::Abs(CustomBrush.ImageSize.Y - 48.0) > 0.01)
	{
		return 4;
	}
	if (CustomBrush.DrawAs != ESlateBrushDrawType::Image || !IconImage.GetIsEnabled())
	{
		return 5;
	}

	return 0;
}
/** @end */

/**
 * @begin border-brush-padding-and-alignment
 * @summary Verifies UBorder brush, brush color, content color, padding, and horizontal/vertical alignment setters.
 * @topic Deferred
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UBorder FrameBorder = Cast<UBorder>(NewObject(GetTransientPackage(), UBorder::StaticClass()));
	UTextBlock ChildText = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	if (FrameBorder == nullptr || ChildText == nullptr)
	{
		return 2;
	}

	FrameBorder.SetContent(ChildText);
	if (FrameBorder.GetContent() != ChildText)
	{
		return 3;
	}

	FSlateBrush PanelBrush(FLinearColor(0.15f, 0.2f, 0.25f, 1.0f));
	PanelBrush.Margin = FMargin(2.0f, 2.0f, 2.0f, 2.0f);
	FrameBorder.SetBrush(PanelBrush);

	FLinearColor BorderTint(0.8f, 0.4f, 0.2f, 0.9f);
	FLinearColor ContentTint(0.9f, 0.95f, 1.0f, 0.85f);
	FrameBorder.SetBrushColor(BorderTint);
	FrameBorder.SetContentColorAndOpacity(ContentTint);

	FMargin Pad(10.0f, 12.0f, 14.0f, 16.0f);
	FrameBorder.SetPadding(Pad);
	FrameBorder.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
	FrameBorder.SetVerticalAlignment(EVerticalAlignment::VAlign_Bottom);

	if (ChildText.GetParent() != FrameBorder || !FrameBorder.GetIsEnabled())
	{
		return 4;
	}

	return 0;
}
/** @end */
