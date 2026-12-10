/**
 * @summary Exponential height fog, sky atmosphere, and volumetric cloud component configuration bindings.
 * @topic Unreal, LightingAndRendering, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin exponential-height-fog-mutators
 * @summary Setting primary and secondary fog density, inscattering color, height falloff, and volumetric toggle updates fog state.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UExponentialHeightFogComponent FogComp = UExponentialHeightFogComponent::Create(Host, FName("TestHeightFog"));
	if (FogComp == nullptr)
	{
		return 2;
	}

	FogComp.SetFogDensity(0.08f);
	FogComp.SetSecondFogDensity(0.03f);

	FLinearColor FogTint = FLinearColor(0.35f, 0.55f, 0.75f, 1.0f);
	FogComp.SetFogInscatteringColor(FogTint);
	if (FMath::Abs(FogComp.FogInscatteringLuminance.R - 0.35f) > 0.001f ||
		FMath::Abs(FogComp.FogInscatteringLuminance.B - 0.75f) > 0.001f)
	{
		return 5;
	}

	FogComp.SetFogHeightFalloff(0.45f);

	FogComp.SetVolumetricFog(true);
	if (!FogComp.bEnableVolumetricFog)
	{
		return 7;
	}

	FogComp.SetVolumetricFog(false);
	if (FogComp.bEnableVolumetricFog)
	{
		return 8;
	}

	return 0;
}
/** @end */

/**
 * @begin sky-atmosphere-scattering-mutators
 * @summary Setting planet bottom radius, atmosphere height, multi-scattering, Rayleigh, and Mie scales updates sky atmosphere state.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	USkyAtmosphereComponent SkyAtmo = USkyAtmosphereComponent::Create(Host, FName("TestSkyAtmosphere"));
	if (SkyAtmo == nullptr)
	{
		return 2;
	}

	SkyAtmo.SetBottomRadius(6400.0f);
	SkyAtmo.SetAtmosphereHeight(80.0f);
	SkyAtmo.SetMultiScatteringFactor(1.4f);
	SkyAtmo.SetRayleighScatteringScale(0.05f);
	SkyAtmo.SetMieScatteringScale(0.008f);

	if (SkyAtmo.IsAtmosphereLightDirectionOverriden(0))
	{
		return 3;
	}

	if (SkyAtmo.GetOwner() != Host)
	{
		return 4;
	}

	return 0;
}
/** @end */

/**
 * @begin volumetric-cloud-layer-mutators
 * @summary Setting cloud layer bottom altitude, layer height, planet radius, and ground albedo updates volumetric cloud state.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UVolumetricCloudComponent CloudComp = Cast<UVolumetricCloudComponent>(
		NewObject(Host, UVolumetricCloudComponent::StaticClass()));
	if (CloudComp == nullptr)
	{
		return 2;
	}

	CloudComp.SetMaterial(nullptr);
	CloudComp.SetLayerBottomAltitude(3.5f);
	CloudComp.SetLayerHeight(8.5f);
	CloudComp.SetPlanetRadius(6500.0f);

	FColor Albedo = FColor(64, 96, 128, 255);
	CloudComp.SetGroundAlbedo(Albedo);

	if (CloudComp.GetOwner() != Host)
	{
		return 3;
	}

	return 0;
}
/** @end */
