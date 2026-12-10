/**
 * @summary Headless verification of all nineteen explicit UAudioComponent bindings.
 * @topic Unreal, Audio, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin audio-component-playback-and-gain
 * @summary Verifies SetSound, SetAttenuationSettings, Play, Stop, IsPlaying, SetPaused, SetVolumeMultiplier, SetPitchMultiplier, and SetUISound on a spawned actor component.
 */
UCLASS()
class AAudioPlaybackHostActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	UAudioComponent Audio;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AAudioPlaybackHostActor Host = Cast<AAudioPlaybackHostActor>(SpawnActor(AAudioPlaybackHostActor::StaticClass()));
	if (Host == nullptr)
	{
		return 2;
	}

	UAudioComponent Audio = Host.Audio;
	if (Audio == nullptr)
	{
		return 3;
	}

	USoundWave Wave = Cast<USoundWave>(NewObject(GetTransientPackage(), USoundWave::StaticClass()));
	USoundAttenuation Attenuation = Cast<USoundAttenuation>(NewObject(GetTransientPackage(), USoundAttenuation::StaticClass()));
	if (Wave == nullptr || Attenuation == nullptr)
	{
		return 4;
	}

	Audio.SetSound(Wave);
	Audio.SetAttenuationSettings(Attenuation);
	Audio.SetVolumeMultiplier(0.75f);
	Audio.SetPitchMultiplier(1.25f);

	Audio.SetUISound(true);
	if (!Audio.GetbIsUISound())
	{
		Host.DestroyActor();
		return 9;
	}

	Audio.SetUISound(false);
	if (Audio.GetbIsUISound())
	{
		Host.DestroyActor();
		return 10;
	}

	Audio.Play(0.0f);
	Audio.SetPaused(true);
	Audio.SetPaused(false);
	Audio.Stop();
	if (Audio.IsPlaying())
	{
		return 11;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin audio-component-fades-and-filters
 * @summary Verifies FadeIn, AdjustVolume, FadeOut, and low-pass and high-pass filter controls on UAudioComponent.
 */
UCLASS()
class AAudioFilterHostActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	UAudioComponent Audio;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AAudioFilterHostActor Host = Cast<AAudioFilterHostActor>(SpawnActor(AAudioFilterHostActor::StaticClass()));
	if (Host == nullptr || Host.Audio == nullptr)
	{
		return 2;
	}

	UAudioComponent Audio = Host.Audio;
	USoundWave Wave = Cast<USoundWave>(NewObject(GetTransientPackage(), USoundWave::StaticClass()));
	if (Wave == nullptr)
	{
		return 3;
	}

	Audio.SetSound(Wave);
	Audio.FadeIn(0.25f, 0.9f, 0.0f, EAudioFaderCurve::Linear);
	Audio.AdjustVolume(0.2f, 0.5f, EAudioFaderCurve::Logarithmic);
	Audio.FadeOut(0.15f, 0.0f, EAudioFaderCurve::SCurve);

	Audio.SetLowPassFilterEnabled(true);
	Audio.SetLowPassFilterFrequency(4200.0f);
	Audio.SetLowPassFilterEnabled(false);
	Audio.SetbEnableLowPassFilter(true);
	if (!Audio.GetbEnableLowPassFilter())
	{
		Host.DestroyActor();
		return 4;
	}
	Audio.SetbEnableLowPassFilter(false);
	if (Audio.GetbEnableLowPassFilter())
	{
		Host.DestroyActor();
		return 6;
	}

	Audio.SetHighPassFilterEnabled(true);
	Audio.SetHighPassFilterFrequency(320.0f);
	Audio.SetHighPassFilterEnabled(false);
	Audio.SetbEnableHighPassFilter(true);
	if (!Audio.GetbEnableHighPassFilter())
	{
		Host.DestroyActor();
		return 7;
	}
	Audio.SetbEnableHighPassFilter(false);
	if (Audio.GetbEnableHighPassFilter())
	{
		Host.DestroyActor();
		return 9;
	}

	Audio.Stop();
	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin audio-component-typed-parameters
 * @summary Verifies SetBoolParameter, SetFloatParameter, and SetIntParameter on UAudioComponent without crashing under null audio device.
 */
UCLASS()
class AAudioParameterHostActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	UAudioComponent Audio;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AAudioParameterHostActor Host = Cast<AAudioParameterHostActor>(SpawnActor(AAudioParameterHostActor::StaticClass()));
	if (Host == nullptr || Host.Audio == nullptr)
	{
		return 2;
	}

	UAudioComponent Audio = Host.Audio;
	Audio.SetBoolParameter(FName("IsUnderwater"), true);
	Audio.SetFloatParameter(FName("EngineRpm"), 3450.5f);
	Audio.SetIntParameter(FName("SurfaceIndex"), 4);

	Audio.SetBoolParameter(FName("IsUnderwater"), false);
	Audio.SetFloatParameter(FName("EngineRpm"), 0.0f);
	Audio.SetIntParameter(FName("SurfaceIndex"), 0);

	Audio.SetSound(nullptr);
	Audio.SetAttenuationSettings(nullptr);
	if (Audio.IsPlaying())
	{
		Host.DestroyActor();
		return 3;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */
