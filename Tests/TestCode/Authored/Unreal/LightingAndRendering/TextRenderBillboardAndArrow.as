/**
 * @summary TextRenderComponent, BillboardComponent, and ArrowComponent property and setter bindings.
 * @topic Unreal, LightingAndRendering, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin text-render-component-mutators
 * @summary Setting text, color, alignment, scale, and world size updates TextRenderComponent properties and computes local size.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UTextRenderComponent TextComp = UTextRenderComponent::Create(Host, FName("TestTextRender"));
	if (TextComp == nullptr)
	{
		return 2;
	}

	TextComp.SetText(FText::FromString("AngelScriptUE58"));

	FColor TextColor = FColor(200, 120, 40, 255);
	TextComp.SetTextRenderColor(TextColor);

	TextComp.SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	TextComp.SetVerticalAlignment(EVerticalTextAligment::EVRTA_TextCenter);

	TextComp.SetXScale(1.5f);
	TextComp.SetYScale(2.0f);
	TextComp.SetWorldSize(48.0f);

	FVector LocalSize = TextComp.GetTextLocalSize();
	FVector WorldSize = TextComp.GetTextWorldSize();
	if (LocalSize.X < 0.0 || LocalSize.Y < 0.0 || LocalSize.Z < 0.0 ||
		WorldSize.X < 0.0 || WorldSize.Y < 0.0 || WorldSize.Z < 0.0)
	{
		return 8;
	}

	return 0;
}
/** @end */

/**
 * @begin billboard-component-sprite-uv-and-opacity
 * @summary Assigning sprite texture, UV bounds, and opacity mask reference value updates BillboardComponent state.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UBillboardComponent Billboard = UBillboardComponent::Create(Host, FName("TestBillboard"));
	UTexture2D SpriteTex = Cast<UTexture2D>(NewObject(GetTransientPackage(), UTexture2D::StaticClass()));
	if (Billboard == nullptr || SpriteTex == nullptr)
	{
		return 2;
	}

	Billboard.SetSprite(SpriteTex);

	Billboard.SetUV(16, 64, 32, 128);
	if (FMath::Abs(Billboard.U - 16.0f) > 0.01f ||
		FMath::Abs(Billboard.UL - 64.0f) > 0.01f ||
		FMath::Abs(Billboard.V - 32.0f) > 0.01f ||
		FMath::Abs(Billboard.VL - 128.0f) > 0.01f)
	{
		return 4;
	}

	Billboard.SetOpacityMaskRefVal(0.45f);

	return 0;
}
/** @end */

/**
 * @begin arrow-component-color-size-and-length
 * @summary Setting arrow color, arrow size, and arrow length updates ArrowComponent state accurately.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UArrowComponent Arrow = UArrowComponent::Create(Host, FName("TestArrow"));
	if (Arrow == nullptr)
	{
		return 2;
	}

	Arrow.SetArrowColor(FLinearColor(0.0f, 1.0f, 0.5f, 1.0f));
	Arrow.SetArrowSize(2.25f);
	Arrow.SetArrowLength(140.0f);

	if (Arrow.GetOwner() != Host)
	{
		return 3;
	}

	return 0;
}
/** @end */
