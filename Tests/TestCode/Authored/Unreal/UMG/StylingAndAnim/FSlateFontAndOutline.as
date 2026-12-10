/**
 * @summary Covers all ten FSlateFontInfo properties and all six FFontOutlineSettings properties.
 * @topic Unreal, UMG, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin slate-font-info-properties
 * @summary Verifies read and write round-trip for every bound FSlateFontInfo property.
 * @topic Deferred
 */
UCLASS()
class UFontHolderProbe : UObject
{
}

int VerifyGroup()
{
	UMaterial FontMat = Cast<UMaterial>(NewObject(GetTransientPackage(), UMaterial::StaticClass()));
	UObject FontHolder = NewObject(GetTransientPackage(), UFontHolderProbe::StaticClass());
	if (FontMat == nullptr || FontHolder == nullptr)
	{
		return 1;
	}

	FSlateFontInfo FontInfo;
	FontInfo.FontObject = FontHolder;
	FontInfo.FontMaterial = FontMat;
	FontInfo.TypefaceFontName = FName("SemiBold");
	FontInfo.Size = 26.5f;
	FontInfo.LetterSpacing = 75;
	FontInfo.SkewAmount = 0.35f;
	FontInfo.bForceMonospaced = true;
	FontInfo.bMaterialIsStencil = true;
	FontInfo.MonospacedWidth = 1.25f;

	if (FontInfo.FontObject != FontHolder || FontInfo.FontMaterial != FontMat)
	{
		return 2;
	}
	if (FontInfo.TypefaceFontName != FName("SemiBold"))
	{
		return 3;
	}
	if (FMath::Abs(FontInfo.Size - 26.5f) > 0.01f || FontInfo.LetterSpacing != 75)
	{
		return 4;
	}
	if (FMath::Abs(FontInfo.SkewAmount - 0.35f) > 0.01f)
	{
		return 5;
	}
	if (!FontInfo.bForceMonospaced || !FontInfo.bMaterialIsStencil)
	{
		return 6;
	}
	if (FMath::Abs(FontInfo.MonospacedWidth - 1.25f) > 0.01f)
	{
		return 7;
	}

	return 0;
}
/** @end */

/**
 * @begin font-outline-settings-and-nesting
 * @summary Verifies all six FFontOutlineSettings properties standalone and nested inside FSlateFontInfo.
 * @topic Deferred
 */
int VerifyGroup()
{
	UMaterial OutlineMat = Cast<UMaterial>(NewObject(GetTransientPackage(), UMaterial::StaticClass()));
	if (OutlineMat == nullptr)
	{
		return 1;
	}

	FFontOutlineSettings Outline;
	Outline.OutlineSize = 4;
	Outline.bMiteredCorners = true;
	Outline.bSeparateFillAlpha = true;
	Outline.bApplyOutlineToDropShadows = true;
	Outline.OutlineMaterial = OutlineMat;
	Outline.OutlineColor = FLinearColor(0.05f, 0.1f, 0.2f, 0.95f);

	if (Outline.OutlineSize != 4)
	{
		return 2;
	}
	if (!Outline.bMiteredCorners || !Outline.bSeparateFillAlpha || !Outline.bApplyOutlineToDropShadows)
	{
		return 3;
	}
	if (Outline.OutlineMaterial != OutlineMat)
	{
		return 4;
	}
	if (FMath::Abs(Outline.OutlineColor.B - 0.2f) > 0.01f || FMath::Abs(Outline.OutlineColor.A - 0.95f) > 0.01f)
	{
		return 5;
	}

	FSlateFontInfo FontInfo;
	FontInfo.Size = 20.0f;
	FontInfo.OutlineSettings = Outline;

	if (FontInfo.OutlineSettings.OutlineSize != 4 || FontInfo.OutlineSettings.OutlineMaterial != OutlineMat)
	{
		return 6;
	}
	if (!FontInfo.OutlineSettings.bMiteredCorners || FMath::Abs(FontInfo.OutlineSettings.OutlineColor.R - 0.05f) > 0.01f)
	{
		return 7;
	}

	return 0;
}
/** @end */
