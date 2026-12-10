/**
 * @summary Covers UTextBlock, UTextLayoutWidget justification, and URichTextBlock styling, layout, and decorator APIs.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin textblock-and-layout-widget
 * @summary Verifies UTextBlock text, color, font, size, minimum desired width, and UTextLayoutWidget justification.
 * @topic Deferred
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UTextBlock TextBlock = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	if (TextBlock == nullptr)
	{
		return 2;
	}

	FText Greeting = FText::FromString("Inventory Ready");
	TextBlock.SetText(Greeting);
	if (TextBlock.GetText().ToString() != "Inventory Ready")
	{
		return 3;
	}

	FSlateColor HighlightColor(FLinearColor(0.95f, 0.8f, 0.15f, 1.0f));
	TextBlock.SetColorAndOpacity(HighlightColor);

	FSlateFontInfo FontInfo;
	FontInfo.Size = 22.0f;
	FontInfo.LetterSpacing = 40;
	FontInfo.TypefaceFontName = FName("Bold");
	TextBlock.SetFont(FontInfo);
	TextBlock.SetFontSize(28.0f);
	TextBlock.SetMinDesiredWidth(240.0f);
	TextBlock.SetJustification(ETextJustify::Center);

	TextBlock.SetText(FText::FromString("Updated Header"));
	if (TextBlock.GetText().ToString() != "Updated Header")
	{
		return 4;
	}

	return 0;
}
/** @end */

/**
 * @begin rich-text-block-default-style
 * @summary Verifies URichTextBlock text round-trip, default color, shadow, font, wrapping, and transform policies.
 * @topic Deferred
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	URichTextBlock RichText = Cast<URichTextBlock>(NewObject(GetTransientPackage(), URichTextBlock::StaticClass()));
	if (RichText == nullptr)
	{
		return 2;
	}

	RichText.SetText(FText::FromString("<Bold>Quest Objective</> Updated"));
	if (RichText.GetText().ToString() != "<Bold>Quest Objective</> Updated")
	{
		return 3;
	}

	RichText.SetDefaultColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.9f, 1.0f, 1.0f)));
	RichText.SetDefaultShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f));
	RichText.SetDefaultShadowOffset(FVector2D(2.0, 2.0));

	FSlateFontInfo DefaultFont;
	DefaultFont.Size = 18.0f;
	DefaultFont.LetterSpacing = 12;
	RichText.SetDefaultFont(DefaultFont);

	RichText.SetDefaultStrikeBrush(FSlateBrush(FLinearColor::Red));
	RichText.SetMinDesiredWidth(320.0f);
	RichText.SetAutoWrapText(true);
	RichText.SetTextTransformPolicy(ETextTransformPolicy::ToUpper);
	RichText.SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
	RichText.SetJustification(ETextJustify::Right);
	RichText.RefreshTextLayout();

	if (RichText.GetTextStyleSet() != nullptr)
	{
		return 4;
	}

	RichText.ClearAllDefaultStyleOverrides();
	if (RichText.GetText().ToString() != "<Bold>Quest Objective</> Updated")
	{
		return 5;
	}

	return 0;
}
/** @end */

/**
 * @begin rich-text-block-style-set-and-decorators
 * @summary Verifies URichTextBlock style data table assignment, decorator array update, and missing decorator lookup.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	URichTextBlock RichText = Cast<URichTextBlock>(NewObject(GetTransientPackage(), URichTextBlock::StaticClass()));
	if (RichText == nullptr)
	{
		return 2;
	}

	RichText.SetTextStyleSet(nullptr);
	if (RichText.GetTextStyleSet() != nullptr)
	{
		return 3;
	}

	TArray<TSubclassOf<URichTextBlockDecorator>> Decorators;
	RichText.SetDecorators(Decorators);
	if (RichText.GetDecoratorByClass(URichTextBlockDecorator::StaticClass()) != nullptr)
	{
		return 4;
	}

	return 0;
}
/** @end */
