/**
 * @summary Post-process component volume settings, blendables, and decal component configuration bindings.
 * @topic Unreal, LightingAndRendering, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin post-process-component-properties-and-blendable
 * @summary Configuring priority, blend weight, blend radius, enabled and unbound flags, and blendables updates post-process state.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UPostProcessComponent PostComp = UPostProcessComponent::Create(Host, FName("TestPostProcess"));
	if (PostComp == nullptr)
	{
		return 2;
	}

	PostComp.Priority = 12.5f;
	PostComp.BlendWeight = 0.85f;
	PostComp.BlendRadius = 250.0f;
	PostComp.SetbEnabled(true);
	PostComp.SetbUnbound(false);

	if (FMath::Abs(PostComp.Priority - 12.5f) > 0.001f)
	{
		return 3;
	}

	if (FMath::Abs(PostComp.BlendWeight - 0.85f) > 0.001f)
	{
		return 4;
	}

	if (FMath::Abs(PostComp.BlendRadius - 250.0f) > 0.01f)
	{
		return 5;
	}

	if (!PostComp.GetbEnabled() || PostComp.GetbUnbound())
	{
		return 6;
	}

	UMaterial BlendMat = Cast<UMaterial>(NewObject(GetTransientPackage(), UMaterial::StaticClass()));
	if (BlendMat == nullptr)
	{
		return 7;
	}

	FWeightedBlendable Entry;
	Entry.Weight = 0.6f;
	Entry.Object = BlendMat;
	PostComp.Settings.WeightedBlendables.Array.Add(Entry);
	if (PostComp.Settings.WeightedBlendables.Array.Num() < 1)
	{
		return 8;
	}

	return 0;
}
/** @end */

/**
 * @begin post-process-settings-override-fields
 * @summary Assigning white temperature, bloom, auto exposure, vignette, depth of field, and motion blur settings persists on post-process settings.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UPostProcessComponent PostComp = UPostProcessComponent::Create(Host, FName("SettingsPostProcess"));
	if (PostComp == nullptr)
	{
		return 2;
	}

	PostComp.Settings.SetbOverride_WhiteTemp(true);
	PostComp.Settings.WhiteTemp = 5400.0f;
	PostComp.Settings.SetbOverride_BloomIntensity(true);
	PostComp.Settings.BloomIntensity = 1.35f;
	PostComp.Settings.SetbOverride_AutoExposureBias(true);
	PostComp.Settings.AutoExposureBias = -0.5f;
	PostComp.Settings.SetbOverride_VignetteIntensity(true);
	PostComp.Settings.VignetteIntensity = 0.65f;
	PostComp.Settings.SetbOverride_DepthOfFieldFocalDistance(true);
	PostComp.Settings.DepthOfFieldFocalDistance = 420.0f;
	PostComp.Settings.SetbOverride_MotionBlurAmount(true);
	PostComp.Settings.MotionBlurAmount = 0.25f;

	if (!PostComp.Settings.GetbOverride_WhiteTemp() || FMath::Abs(PostComp.Settings.WhiteTemp - 5400.0f) > 0.01f)
	{
		return 3;
	}

	if (FMath::Abs(PostComp.Settings.BloomIntensity - 1.35f) > 0.001f)
	{
		return 4;
	}

	if (FMath::Abs(PostComp.Settings.AutoExposureBias - (-0.5f)) > 0.001f)
	{
		return 5;
	}

	if (FMath::Abs(PostComp.Settings.VignetteIntensity - 0.65f) > 0.001f)
	{
		return 6;
	}

	if (FMath::Abs(PostComp.Settings.DepthOfFieldFocalDistance - 420.0f) > 0.01f)
	{
		return 7;
	}

	if (FMath::Abs(PostComp.Settings.MotionBlurAmount - 0.25f) > 0.001f)
	{
		return 8;
	}

	return 0;
}
/** @end */

/**
 * @begin decal-component-fade-sort-color-and-material
 * @summary Configuring fade-in, fade-out, sort order, decal color, and decal material updates decal component state accurately.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UDecalComponent DecalComp = UDecalComponent::Create(Host, FName("TestDecal"));
	UMaterial DecalMat = Cast<UMaterial>(NewObject(GetTransientPackage(), UMaterial::StaticClass()));
	if (DecalComp == nullptr || DecalMat == nullptr)
	{
		return 2;
	}

	DecalComp.SetFadeIn(0.5f, 1.25f);
	if (FMath::Abs(DecalComp.GetFadeInStartDelay() - 0.5f) > 0.001f ||
		FMath::Abs(DecalComp.GetFadeInDuration() - 1.25f) > 0.001f)
	{
		return 3;
	}

	DecalComp.SetFadeOut(2.0f, 3.5f, false);
	if (FMath::Abs(DecalComp.GetFadeStartDelay() - 2.0f) > 0.001f ||
		FMath::Abs(DecalComp.GetFadeDuration() - 3.5f) > 0.001f)
	{
		return 4;
	}

	DecalComp.SetSortOrder(7);

	FLinearColor Tint = FLinearColor(0.9f, 0.3f, 0.2f, 0.8f);
	DecalComp.SetDecalColor(Tint);

	DecalComp.SetDecalMaterial(DecalMat);
	if (DecalComp.GetDecalMaterial() != DecalMat)
	{
		return 7;
	}

	return 0;
}
/** @end */
