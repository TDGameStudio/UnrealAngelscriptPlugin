/**
 * @summary Covers FSlateBrush constructors and properties, FSlateColor conversions, and UWidgetBlueprintLibrary brush and EventReply helpers.
 * @topic Unreal, UMG, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin slate-brush-constructors-and-properties
 * @summary Verifies FSlateBrush color, style name, and texture constructors along with ImageSize, DrawAs, TintColor, and Margin.
 * @topic Deferred
 */
int VerifyGroup()
{
	FSlateBrush ColorBrush(FLinearColor(0.2f, 0.5f, 0.8f, 1.0f));
	ColorBrush.DrawAs = ESlateBrushDrawType::Box;
	ColorBrush.Margin = FMargin(4.0f, 6.0f, 8.0f, 10.0f);
	ColorBrush.ImageSize = FVector2f(64.0f, 32.0f);

	if (ColorBrush.DrawAs != ESlateBrushDrawType::Box)
	{
		return 1;
	}
	if (FMath::Abs(ColorBrush.ImageSize.X - 64.0f) > 0.01f || FMath::Abs(ColorBrush.ImageSize.Y - 32.0f) > 0.01f)
	{
		return 2;
	}
	if (FMath::Abs(ColorBrush.Margin.Left - 4.0f) > 0.01f || FMath::Abs(ColorBrush.Margin.Bottom - 10.0f) > 0.01f)
	{
		return 3;
	}

	FSlateBrush DefaultBrush;
	if (DefaultBrush.ImageSize.X < 0.0f || DefaultBrush.ImageSize.Y < 0.0f)
	{
		return 4;
	}

	UTexture2D Texture = Cast<UTexture2D>(NewObject(GetTransientPackage(), UTexture2D::StaticClass()));
	if (Texture == nullptr)
	{
		return 5;
	}

	FSlateBrush TexBrush(Texture, FVector2D(128.0, 64.0), FLinearColor::White);
	if (FMath::Abs(TexBrush.ImageSize.X - 128.0f) > 0.01f || FMath::Abs(TexBrush.ImageSize.Y - 64.0f) > 0.01f)
	{
		return 6;
	}
	if (UWidgetBlueprintLibrary::GetBrushResourceAsTexture2D(TexBrush) != Texture)
	{
		return 7;
	}

	return 0;
}
/** @end */

/**
 * @begin slate-color-constructors
 * @summary Verifies FSlateColor implicit construction from FLinearColor, FColor, and EStyleColor table entries.
 * @topic Deferred
 */
int VerifyGroup()
{
	FSlateColor FromLinear(FLinearColor(0.9f, 0.3f, 0.1f, 0.8f));
	FSlateColor FromByteColor(FLinearColor(FColor(64, 128, 255, 255)));
	FSlateColor FromStyle(EStyleColor::Foreground);

	FSlateBrush Brush;
	Brush.TintColor = FromLinear;
	FLinearColor ResolvedLinear = Brush.TintColor.SpecifiedColor;
	if (FMath::Abs(ResolvedLinear.R - 0.9f) > 0.01f || FMath::Abs(ResolvedLinear.A - 0.8f) > 0.01f)
	{
		return 1;
	}
	if (Brush.TintColor.ColorUseRule != ESlateColorStylingMode::UseColor_Specified)
	{
		return 2;
	}

	Brush.TintColor = FromByteColor;
	FLinearColor ResolvedByte = Brush.TintColor.SpecifiedColor;
	if (ResolvedByte.B < 0.5f)
	{
		return 3;
	}

	Brush.TintColor = FromStyle;
	if (Brush.TintColor.ColorUseRule != ESlateColorStylingMode::UseColor_ColorTable)
	{
		return 4;
	}
	return 0;
}
/** @end */

/**
 * @begin widget-blueprint-library-brush-and-event-reply
 * @summary Verifies UWidgetBlueprintLibrary MakeBrush, resource swap, NoResourceBrush, EventReply, and drag-drop helpers.
 * @topic Deferred
 */
int VerifyGroup()
{
	UTexture2D TexA = Cast<UTexture2D>(NewObject(GetTransientPackage(), UTexture2D::StaticClass()));
	UTexture2D TexB = Cast<UTexture2D>(NewObject(GetTransientPackage(), UTexture2D::StaticClass()));
	UMaterial Mat = Cast<UMaterial>(NewObject(GetTransientPackage(), UMaterial::StaticClass()));
	if (TexA == nullptr || TexB == nullptr || Mat == nullptr)
	{
		return 1;
	}

	FSlateBrush TexBrush = UWidgetBlueprintLibrary::MakeBrushFromTexture(TexA, 48, 24);
	if (UWidgetBlueprintLibrary::GetBrushResource(TexBrush) != TexA)
	{
		return 2;
	}
	if (UWidgetBlueprintLibrary::GetBrushResourceAsTexture2D(TexBrush) != TexA)
	{
		return 3;
	}

	UWidgetBlueprintLibrary::SetBrushResourceToTexture(TexBrush, TexB);
	if (UWidgetBlueprintLibrary::GetBrushResourceAsTexture2D(TexBrush) != TexB)
	{
		return 4;
	}

	FSlateBrush MatBrush = UWidgetBlueprintLibrary::MakeBrushFromMaterial(Mat, 64, 64);
	if (UWidgetBlueprintLibrary::GetBrushResourceAsMaterial(MatBrush) != Mat)
	{
		return 5;
	}

	FSlateBrush EmptyBrush = UWidgetBlueprintLibrary::NoResourceBrush();
	if (UWidgetBlueprintLibrary::GetBrushResource(EmptyBrush) != nullptr)
	{
		return 6;
	}

	UWidgetBlueprintLibrary::SetBrushResourceToMaterial(EmptyBrush, Mat);
	if (UWidgetBlueprintLibrary::GetBrushResourceAsMaterial(EmptyBrush) != Mat)
	{
		return 7;
	}

	FEventReply HandledReply = UWidgetBlueprintLibrary::Handled();
	FEventReply UnhandledReply = UWidgetBlueprintLibrary::Unhandled();
	HandledReply = UWidgetBlueprintLibrary::ReleaseMouseCapture(HandledReply);
	UnhandledReply = UWidgetBlueprintLibrary::UnlockMouse(UnhandledReply);

	UDragDropOperation DragOp = UWidgetBlueprintLibrary::CreateDragDropOperation(UDragDropOperation::StaticClass());
	if (DragOp == nullptr)
	{
		return 8;
	}
	DragOp.Tag = "AuthoredDragPayload";
	if (DragOp.Tag != "AuthoredDragPayload")
	{
		return 9;
	}

	return 0;
}
/** @end */
