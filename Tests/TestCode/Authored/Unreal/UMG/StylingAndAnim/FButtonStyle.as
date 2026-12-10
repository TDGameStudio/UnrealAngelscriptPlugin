/**
 * @summary Covers all six bound FButtonStyle brush and padding properties and value-copy semantics.
 * @topic Unreal, UMG, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin button-style-brushes-and-paddings
 * @summary Verifies Normal, Hovered, Pressed, Disabled brushes and NormalPadding/PressedPadding on FButtonStyle.
 * @topic Deferred
 */
int VerifyGroup()
{
	FButtonStyle Style;

	Style.Normal = FSlateBrush(FLinearColor(0.2f, 0.3f, 0.4f, 1.0f));
	Style.Normal.DrawAs = ESlateBrushDrawType::RoundedBox;
	Style.Normal.ImageSize = FVector2f(160.0f, 44.0f);

	Style.Hovered = FSlateBrush(FLinearColor(0.35f, 0.45f, 0.6f, 1.0f));
	Style.Hovered.DrawAs = ESlateBrushDrawType::Box;
	Style.Hovered.ImageSize = FVector2f(160.0f, 44.0f);

	Style.Pressed = FSlateBrush(FLinearColor(0.1f, 0.15f, 0.25f, 1.0f));
	Style.Pressed.DrawAs = ESlateBrushDrawType::Border;

	Style.Disabled = FSlateBrush(FLinearColor(0.15f, 0.15f, 0.15f, 0.4f));
	Style.Disabled.DrawAs = ESlateBrushDrawType::Image;

	Style.NormalPadding = FMargin(12.0f, 6.0f, 12.0f, 6.0f);
	Style.PressedPadding = FMargin(12.0f, 8.0f, 12.0f, 4.0f);

	if (Style.Normal.DrawAs != ESlateBrushDrawType::RoundedBox || FMath::Abs(Style.Normal.ImageSize.X - 160.0f) > 0.01f)
	{
		return 1;
	}
	if (Style.Hovered.DrawAs != ESlateBrushDrawType::Box || FMath::Abs(Style.Hovered.ImageSize.Y - 44.0f) > 0.01f)
	{
		return 2;
	}
	if (Style.Pressed.DrawAs != ESlateBrushDrawType::Border || Style.Disabled.DrawAs != ESlateBrushDrawType::Image)
	{
		return 3;
	}
	if (FMath::Abs(Style.NormalPadding.Left - 12.0f) > 0.01f || FMath::Abs(Style.NormalPadding.Top - 6.0f) > 0.01f)
	{
		return 4;
	}
	if (FMath::Abs(Style.PressedPadding.Top - 8.0f) > 0.01f || FMath::Abs(Style.PressedPadding.Bottom - 4.0f) > 0.01f)
	{
		return 5;
	}

	return 0;
}
/** @end */

/**
 * @begin button-style-value-copy-isolation
 * @summary Verifies copying FButtonStyle produces an independent value whose mutations do not alias the original.
 * @topic Deferred
 */
int VerifyGroup()
{
	FButtonStyle Original;
	Original.Normal = FSlateBrush(FLinearColor(0.8f, 0.2f, 0.2f, 1.0f));
	Original.NormalPadding = FMargin(4.0f, 4.0f, 4.0f, 4.0f);
	Original.PressedPadding = FMargin(4.0f, 6.0f, 4.0f, 2.0f);

	FButtonStyle Copy = Original;
	Copy.NormalPadding = FMargin(16.0f, 10.0f, 16.0f, 10.0f);
	Copy.PressedPadding = FMargin(16.0f, 12.0f, 16.0f, 8.0f);
	Copy.Normal.ImageSize = FVector2f(200.0f, 60.0f);

	if (FMath::Abs(Original.NormalPadding.Left - 4.0f) > 0.01f)
	{
		return 1;
	}
	if (FMath::Abs(Copy.NormalPadding.Left - 16.0f) > 0.01f)
	{
		return 2;
	}
	if (FMath::Abs(Original.PressedPadding.Bottom - 2.0f) > 0.01f || FMath::Abs(Copy.PressedPadding.Bottom - 8.0f) > 0.01f)
	{
		return 3;
	}
	if (FMath::Abs(Copy.Normal.ImageSize.X - 200.0f) > 0.01f)
	{
		return 4;
	}

	return 0;
}
/** @end */
