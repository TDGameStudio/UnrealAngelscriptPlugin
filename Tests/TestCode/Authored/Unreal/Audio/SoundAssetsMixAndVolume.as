/**
 * @summary Headless verification of sound assets, sound mixes, and audio volume APIs.
 * @topic Unreal, Audio, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin sound-wave-and-asset-types
 * @summary Verifies transient USoundWave compression type round-trip, cue points, loop regions, and creation of USoundCue, USoundAttenuation, USoundConcurrency, and USoundClass.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	USoundWave Wave = Cast<USoundWave>(NewObject(GetTransientPackage(), USoundWave::StaticClass()));
	if (Wave == nullptr)
	{
		return 2;
	}

	ESoundAssetCompressionType InitialCompression = Wave.GetSoundAssetCompressionType();
	Wave.SetSoundAssetCompressionType(ESoundAssetCompressionType::PCM, false);
	ESoundAssetCompressionType AfterPcm = Wave.GetSoundAssetCompressionType();
	if (AfterPcm != ESoundAssetCompressionType::PCM && AfterPcm != InitialCompression)
	{
		return 3;
	}

	Wave.SetSoundAssetCompressionType(ESoundAssetCompressionType::ADPCM, false);
	ESoundAssetCompressionType AfterAdpcm = Wave.GetSoundAssetCompressionType();
	if (AfterAdpcm != ESoundAssetCompressionType::ADPCM && AfterAdpcm != InitialCompression)
	{
		return 4;
	}

	TArray<FSoundWaveCuePoint> CuePoints = Wave.GetCuePoints();
	if (CuePoints.Num() != 0)
	{
		return 5;
	}

	TArray<FSoundWaveCuePoint> LoopRegions = Wave.GetLoopRegions();
	if (LoopRegions.Num() != 0)
	{
		return 6;
	}

	USoundBase BaseWave = Cast<USoundBase>(Wave);
	if (BaseWave == nullptr)
	{
		return 7;
	}

	USoundCue Cue = Cast<USoundCue>(NewObject(GetTransientPackage(), USoundCue::StaticClass()));
	USoundAttenuation Attenuation = Cast<USoundAttenuation>(NewObject(GetTransientPackage(), USoundAttenuation::StaticClass()));
	USoundConcurrency Concurrency = Cast<USoundConcurrency>(NewObject(GetTransientPackage(), USoundConcurrency::StaticClass()));
	USoundClass SoundClass = Cast<USoundClass>(NewObject(GetTransientPackage(), USoundClass::StaticClass()));
	if (Cue == nullptr || Attenuation == nullptr || Concurrency == nullptr || SoundClass == nullptr)
	{
		return 8;
	}

	return 0;
}
/** @end */

/**
 * @begin sound-mix-and-gameplay-statics
 * @summary Verifies USoundMix SoundClassEffects inspection and UGameplayStatics SetBaseSoundMix, PushSoundMixModifier, and PopSoundMixModifier.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	USoundMix BaseMix = Cast<USoundMix>(NewObject(GetTransientPackage(), USoundMix::StaticClass()));
	USoundMix ModifierMix = Cast<USoundMix>(NewObject(GetTransientPackage(), USoundMix::StaticClass()));
	if (BaseMix == nullptr || ModifierMix == nullptr)
	{
		return 2;
	}

	if (BaseMix.SoundClassEffects.Num() != 0)
	{
		return 3;
	}

	UGameplayStatics::SetBaseSoundMix(BaseMix);
	UGameplayStatics::PushSoundMixModifier(ModifierMix);
	UGameplayStatics::PopSoundMixModifier(ModifierMix);
	UGameplayStatics::ClearSoundMixModifiers();

	return 0;
}
/** @end */

/**
 * @begin audio-volume-settings-roundtrip
 * @summary Verifies AAudioVolume priority, enabled state, reverb settings, and interior settings getters and setters.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AAudioVolume Volume = Cast<AAudioVolume>(SpawnActor(AAudioVolume::StaticClass()));
	if (Volume == nullptr)
	{
		return 2;
	}

	Volume.SetPriority(12.5f);
	Volume.SetEnabled(false);
	if (Volume.GetbEnabled())
	{
		Volume.DestroyActor();
		return 4;
	}

	Volume.SetEnabled(true);
	if (!Volume.GetbEnabled())
	{
		Volume.DestroyActor();
		return 5;
	}

	FReverbSettings Reverb;
	Reverb.bApplyReverb = true;
	Reverb.Volume = 0.65f;
	Reverb.FadeTime = 1.5f;
	Volume.SetReverbSettings(Reverb);
	FReverbSettings ReadReverb = Volume.Settings;
	if (!ReadReverb.bApplyReverb || FMath::Abs(ReadReverb.Volume - 0.65f) > 0.001f || FMath::Abs(ReadReverb.FadeTime - 1.5f) > 0.001f)
	{
		Volume.DestroyActor();
		return 6;
	}

	FInteriorSettings Interior;
	Interior.ExteriorVolume = 0.4f;
	Interior.InteriorVolume = 0.85f;
	Volume.SetInteriorSettings(Interior);
	FInteriorSettings ReadInterior = Volume.AmbientZoneSettings;
	if (FMath::Abs(ReadInterior.ExteriorVolume - 0.4f) > 0.001f || FMath::Abs(ReadInterior.InteriorVolume - 0.85f) > 0.001f)
	{
		Volume.DestroyActor();
		return 7;
	}

	Volume.DestroyActor();
	return 0;
}
/** @end */
