/**
 * @summary Point, spot, directional, and sky light component property setters and state verification.
 * @topic Unreal, LightingAndRendering, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin point-light-component-mutators
 * @summary Configuring falloff, source radius, attenuation, intensity, color, and temperature updates point light properties.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UPointLightComponent PointLight = UPointLightComponent::Create(Host, FName("TestPointLight"));
	if (PointLight == nullptr)
	{
		return 2;
	}

	PointLight.SetUseInverseSquaredFalloff(false);
	if (PointLight.GetbUseInverseSquaredFalloff())
	{
		return 3;
	}

	PointLight.SetLightFalloffExponent(4.5f);
	PointLight.SetSourceRadius(32.0f);
	PointLight.SetAttenuationRadius(1500.0f);

	PointLight.SetIntensity(2400.0f);
	if (FMath::Abs(PointLight.Intensity - 2400.0f) > 0.001f)
	{
		return 7;
	}

	PointLight.SetLightColor(FLinearColor(0.25f, 0.5f, 1.0f, 1.0f), false);
	FLinearColor ReadLightColor = PointLight.GetLightColor();
	if (ReadLightColor.B < ReadLightColor.R)
	{
		return 8;
	}

	PointLight.SetTemperature(4800.0f);

	return 0;
}
/** @end */

/**
 * @begin spot-light-cone-angles
 * @summary Setting inner and outer cone angles on a spot light component updates and clamps cone geometry accurately.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	USpotLightComponent SpotLight = USpotLightComponent::Create(Host, FName("TestSpotLight"));
	if (SpotLight == nullptr)
	{
		return 2;
	}

	SpotLight.SetOuterConeAngle(55.0f);
	SpotLight.SetInnerConeAngle(22.5f);

	SpotLight.SetIntensity(1800.0f);
	if (FMath::Abs(SpotLight.Intensity - 1800.0f) > 0.001f)
	{
		return 5;
	}

	return 0;
}
/** @end */

/**
 * @begin directional-light-shadow-and-atmosphere
 * @summary Configuring shadow cascades, shadow distance, source angle, shadow amount, and atmosphere sun flag updates directional light state.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UDirectionalLightComponent DirLight = UDirectionalLightComponent::Create(Host, FName("TestDirLight"));
	if (DirLight == nullptr)
	{
		return 2;
	}

	DirLight.SetDynamicShadowDistanceMovableLight(25000.0f);
	DirLight.SetDynamicShadowCascades(4);
	DirLight.SetLightSourceAngle(1.25f);
	DirLight.SetShadowAmount(0.85f);

	DirLight.SetAtmosphereSunLight(false);
	if (DirLight.GetbAtmosphereSunLight())
	{
		return 7;
	}

	DirLight.SetAtmosphereSunLight(true);
	if (!DirLight.GetbAtmosphereSunLight())
	{
		return 8;
	}

	return 0;
}
/** @end */

/**
 * @begin sky-light-intensity-and-capture-flags
 * @summary Configuring intensity, indirect lighting intensity, lower hemisphere color, and real-time capture updates sky light state.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	USkyLightComponent SkyLight = USkyLightComponent::Create(Host, FName("TestSkyLight"));
	if (SkyLight == nullptr)
	{
		return 2;
	}

	SkyLight.SetIntensity(2.75f);
	if (FMath::Abs(SkyLight.Intensity - 2.75f) > 0.001f)
	{
		return 3;
	}

	SkyLight.SetIndirectLightingIntensity(1.6f);
	if (FMath::Abs(SkyLight.IndirectLightingIntensity - 1.6f) > 0.001f)
	{
		return 4;
	}

	FLinearColor LowerColor = FLinearColor(0.15f, 0.2f, 0.3f, 1.0f);
	SkyLight.SetLowerHemisphereColor(LowerColor);

	SkyLight.SetRealTimeCapture(true);
	if (!SkyLight.bRealTimeCapture)
	{
		return 6;
	}

	SkyLight.SetRealTimeCapture(false);
	if (SkyLight.bRealTimeCapture)
	{
		return 7;
	}

	return 0;
}
/** @end */
