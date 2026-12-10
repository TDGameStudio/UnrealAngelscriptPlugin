/**
 * @summary Covers UScaleBox, USafeZone, URetainerBox, and UInvalidationBox container and caching APIs.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin scale-box-and-safe-zone
 * @summary Verifies UScaleBox stretch modes and user scale alongside USafeZone side padding toggles.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UScaleBox ScaleBox = Cast<UScaleBox>(NewObject(GetTransientPackage(), UScaleBox::StaticClass()));
	USafeZone SafeZone = Cast<USafeZone>(NewObject(GetTransientPackage(), USafeZone::StaticClass()));
	UTextBlock ContentText = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	if (ScaleBox == nullptr || SafeZone == nullptr || ContentText == nullptr)
	{
		return 2;
	}

	ScaleBox.SetStretch(EStretch::UserSpecified);
	ScaleBox.SetStretchDirection(EStretchDirection::DownOnly);
	ScaleBox.SetUserSpecifiedScale(1.75f);
	ScaleBox.SetIgnoreInheritedScale(true);

	UScaleBoxSlot ScaleSlot = Cast<UScaleBoxSlot>(ScaleBox.SetContent(ContentText));
	if (ScaleSlot == nullptr)
	{
		return 3;
	}
	ScaleSlot.SetPadding(FMargin(4.0f, 4.0f, 4.0f, 4.0f));
	ScaleSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
	ScaleSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);

	if (ScaleSlot.GetContent() != ContentText)
	{
		return 4;
	}
	if (ScaleBox.GetContent() != ContentText || ContentText.GetParent() != ScaleBox)
	{
		return 5;
	}

	SafeZone.SetSidesToPad(true, false, true, false);
	if (!SafeZone.PadLeft || SafeZone.PadRight || !SafeZone.PadTop || SafeZone.PadBottom)
	{
		return 6;
	}

	USafeZoneSlot SafeSlot = Cast<USafeZoneSlot>(SafeZone.SetContent(ScaleBox));
	if (SafeSlot == nullptr || SafeZone.GetContent() != ScaleBox)
	{
		return 7;
	}

	return 0;
}
/** @end */

/**
 * @begin retainer-box-and-invalidation-box
 * @summary Verifies URetainerBox rendering phase, effect material, retain flag, and UInvalidationBox caching controls.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	URetainerBox Retainer = Cast<URetainerBox>(NewObject(GetTransientPackage(), URetainerBox::StaticClass()));
	UInvalidationBox Invalidation = Cast<UInvalidationBox>(NewObject(GetTransientPackage(), UInvalidationBox::StaticClass()));
	UMaterial EffectMat = Cast<UMaterial>(NewObject(GetTransientPackage(), UMaterial::StaticClass()));
	if (Retainer == nullptr || Invalidation == nullptr || EffectMat == nullptr)
	{
		return 2;
	}

	Retainer.SetRenderingPhase(1, 3);
	Retainer.SetEffectMaterial(EffectMat);
	Retainer.SetTextureParameter(FName("RenderTex"));
	Retainer.SetRetainRendering(true);
	Retainer.RequestRender();

	if (Retainer.Phase != 1 || Retainer.PhaseCount != 3)
	{
		return 3;
	}
	if (!Retainer.bRetainRender)
	{
		return 4;
	}

	Invalidation.SetCanCache(false);
	if (Invalidation.GetCanCache())
	{
		return 5;
	}

	Invalidation.SetCanCache(true);
	if (!Invalidation.GetCanCache())
	{
		return 6;
	}

	return 0;
}
/** @end */
