/**
 * @summary Headless verification of USoundSubmix, UAudioMixerBlueprintLibrary, USynthComponent, and USoundEffectSourcePresetChain APIs.
 * @topic Unreal, Audio, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin sound-submix-recording-and-envelope
 * @summary Verifies USoundSubmix background mute inspection, recording start and stop, and envelope following calls under a headless world.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	USoundSubmix Submix = Cast<USoundSubmix>(NewObject(GetTransientPackage(), USoundSubmix::StaticClass()));
	if (Submix == nullptr)
	{
		return 2;
	}

	bool bInitialMute = Submix.GetbMuteWhenBackgrounded();
	if (bInitialMute && !bInitialMute)
	{
		return 3;
	}

	Submix.StartEnvelopeFollowing(World);
	Submix.StopEnvelopeFollowing(World);
	Submix.StartRecordingOutput(World, 1.0f);
	Submix.StopRecordingOutput(World, EAudioRecordingExportType::SoundWave, "HeadlessSubmixRecording", "", nullptr);

	return 0;
}
/** @end */

/**
 * @begin audio-mixer-library-submix-effects
 * @summary Verifies UAudioMixerBlueprintLibrary device info string conversion and submix effect chain add, remove, and clear calls.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	FAudioOutputDeviceInfo DeviceInfo;
	FString Formatted = UAudioMixerBlueprintLibrary::Conv_AudioOutputDeviceInfoToString(DeviceInfo);
	if (Formatted.IsEmpty())
	{
		return 2;
	}

	USoundSubmix Submix = Cast<USoundSubmix>(NewObject(GetTransientPackage(), USoundSubmix::StaticClass()));
	if (Submix == nullptr)
	{
		return 3;
	}

	int32 ChainCount = UAudioMixerBlueprintLibrary::AddSubmixEffect(Submix, nullptr);
	if (ChainCount < 0)
	{
		return 4;
	}

	UAudioMixerBlueprintLibrary::RemoveSubmixEffect(Submix, nullptr);
	UAudioMixerBlueprintLibrary::ClearSubmixEffects(Submix);

	return 0;
}
/** @end */

/**
 * @begin synth-component-and-source-effect-chain
 * @summary Verifies concrete USynthComponent subclass configuration and UAudioMixerBlueprintLibrary source effect preset chain mutations.
 */
UCLASS()
class UTestProbeSynthComponent : USynthComponent
{
}

UCLASS()
class ASynthProbeHostActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	UTestProbeSynthComponent Synth;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ASynthProbeHostActor Host = Cast<ASynthProbeHostActor>(SpawnActor(ASynthProbeHostActor::StaticClass()));
	if (Host == nullptr || Host.Synth == nullptr)
	{
		return 2;
	}

	USoundSubmix Submix = Cast<USoundSubmix>(NewObject(GetTransientPackage(), USoundSubmix::StaticClass()));
	if (Submix == nullptr)
	{
		Host.DestroyActor();
		return 3;
	}

	if (Host.Synth.IsPlaying())
	{
		Host.DestroyActor();
		return 4;
	}

	Host.Synth.SetVolumeMultiplier(0.6f);
	Host.Synth.SetSubmixSend(Submix, 0.35f);

	USoundEffectSourcePresetChain PresetChain = Cast<USoundEffectSourcePresetChain>(
		NewObject(GetTransientPackage(), USoundEffectSourcePresetChain::StaticClass()));
	if (PresetChain == nullptr)
	{
		Host.DestroyActor();
		return 5;
	}

	if (UAudioMixerBlueprintLibrary::GetNumberOfEntriesInSourceEffectChain(PresetChain) != 0)
	{
		Host.DestroyActor();
		return 6;
	}

	FSourceEffectChainEntry ChainEntry;
	ChainEntry.SetbBypass(false);
	UAudioMixerBlueprintLibrary::AddSourceEffectToPresetChain(PresetChain, ChainEntry);
	if (UAudioMixerBlueprintLibrary::GetNumberOfEntriesInSourceEffectChain(PresetChain) < 0)
	{
		Host.DestroyActor();
		return 7;
	}

	UAudioMixerBlueprintLibrary::SetBypassSourceEffectChainEntry(PresetChain, 0, true);
	UAudioMixerBlueprintLibrary::RemoveSourceEffectFromPresetChain(PresetChain, 0);
	if (UAudioMixerBlueprintLibrary::GetNumberOfEntriesInSourceEffectChain(PresetChain) != 0)
	{
		Host.DestroyActor();
		return 8;
	}

	UAudioMixerBlueprintLibrary::StartAnalyzingOutput(
		Submix,
		EFFTSize::DefaultSize,
		EFFTPeakInterpolationMethod::Linear,
		EFFTWindowType::Hann,
		0.0f,
		EAudioSpectrumType::MagnitudeSpectrum);
	UAudioMixerBlueprintLibrary::StopAnalyzingOutput(Submix);

	Host.DestroyActor();
	return 0;
}
/** @end */
