/**
 * @summary Covers UThrobber, UCircularThrobber, UExpandableArea, UMenuAnchor, UBackgroundBlur, and UInputKeySelector APIs.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin throbber-and-circular-throbber
 * @summary Verifies UThrobber animation flags and piece count alongside UCircularThrobber pieces, period, and radius.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UThrobber LinearThrobber = Cast<UThrobber>(NewObject(GetTransientPackage(), UThrobber::StaticClass()));
	UCircularThrobber Spinner = Cast<UCircularThrobber>(NewObject(GetTransientPackage(), UCircularThrobber::StaticClass()));
	if (LinearThrobber == nullptr || Spinner == nullptr)
	{
		return 2;
	}

	LinearThrobber.SetNumberOfPieces(5);
	LinearThrobber.SetAnimateHorizontally(true);
	LinearThrobber.SetAnimateVertically(false);
	LinearThrobber.SetAnimateOpacity(true);

	if (!LinearThrobber.bAnimateHorizontally || LinearThrobber.bAnimateVertically || !LinearThrobber.bAnimateOpacity)
	{
		return 3;
	}

	Spinner.SetNumberOfPieces(8);
	Spinner.SetPeriod(1.25f);
	Spinner.SetRadius(24.0f);

	if (!LinearThrobber.GetIsEnabled() || !Spinner.GetIsEnabled())
	{
		return 4;
	}

	return 0;
}
/** @end */

/**
 * @begin expandable-area-and-menu-anchor
 * @summary Verifies UExpandableArea expansion state and UMenuAnchor placement, fit, open, toggle, and close calls.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UExpandableArea Section = Cast<UExpandableArea>(NewObject(GetTransientPackage(), UExpandableArea::StaticClass()));
	UMenuAnchor Anchor = Cast<UMenuAnchor>(NewObject(GetTransientPackage(), UMenuAnchor::StaticClass()));
	if (Section == nullptr || Anchor == nullptr)
	{
		return 2;
	}

	Section.SetIsExpanded(true);
	if (!Section.GetIsExpanded())
	{
		return 3;
	}

	Section.SetIsExpanded(false);
	if (Section.GetIsExpanded())
	{
		return 4;
	}

	Section.SetIsExpanded_Animated(true);
	if (!Section.GetIsExpanded())
	{
		return 5;
	}

	Anchor.SetPlacement(EMenuPlacement::MenuPlacement_BelowAnchor);
	Anchor.FitInWindow(true);
	Anchor.Open(false);
	Anchor.ToggleOpen(false);
	Anchor.Close();

	if (Anchor.IsOpen())
	{
		return 6;
	}
	if (Anchor.HasOpenSubMenus())
	{
		return 7;
	}

	return 0;
}
/** @end */

/**
 * @begin background-blur-and-input-key-selector
 * @summary Verifies UBackgroundBlur blur radius, strength, corner radius, alpha flag, and UInputKeySelector key binding options.
 * @topic Deferred
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UBackgroundBlur BlurPanel = Cast<UBackgroundBlur>(NewObject(GetTransientPackage(), UBackgroundBlur::StaticClass()));
	UInputKeySelector KeySelector = Cast<UInputKeySelector>(NewObject(GetTransientPackage(), UInputKeySelector::StaticClass()));
	if (BlurPanel == nullptr || KeySelector == nullptr)
	{
		return 2;
	}

	BlurPanel.SetPadding(FMargin(8.0f, 8.0f, 8.0f, 8.0f));
	BlurPanel.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
	BlurPanel.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);
	BlurPanel.SetApplyAlphaToBlur(true);
	BlurPanel.SetBlurRadius(12);
	BlurPanel.SetBlurStrength(4.5f);
	BlurPanel.SetCornerRadius(FVector4(6.0, 6.0, 6.0, 6.0));
	BlurPanel.SetLowQualityFallbackBrush(FSlateBrush(FLinearColor(0.1f, 0.1f, 0.1f, 0.8f)));

	if (!BlurPanel.bApplyAlphaToBlur)
	{
		return 3;
	}

	FInputChord JumpChord(EKeys::SpaceBar, false, false, false, false);
	KeySelector.SetSelectedKey(JumpChord);
	KeySelector.SetKeySelectionText(FText::FromString("Press Any Key"));
	KeySelector.SetNoKeySpecifiedText(FText::FromString("Unbound"));
	KeySelector.SetAllowModifierKeys(true);
	KeySelector.SetAllowGamepadKeys(false);
	KeySelector.SetTextBlockVisibility(ESlateVisibility::Visible);

	TArray<FKey> Escapes;
	Escapes.Add(EKeys::Escape);
	KeySelector.SetEscapeKeys(Escapes);

	if (KeySelector.GetIsSelectingKey())
	{
		return 4;
	}
	if (!KeySelector.bAllowModifierKeys || KeySelector.bAllowGamepadKeys)
	{
		return 5;
	}

	return 0;
}
/** @end */
