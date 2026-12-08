/**
 * @version v1
 * @summary Detects multi-channel stereo SoundWaves referenced by 3D spatialized SoundCues under /Game/Audio/SFX.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * detect-stereo-sound-waves-used-in-spatial-sfx
 */
/**
 * @begin detect-stereo-sound-waves-used-in-spatial-sfx
 * @summary Finds stereo or surround SoundWave assets that are consumed by spatialized 3D SoundCues and flags wasted channels.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio/SFX"), Assets, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeSoftPackageReferences = true;
DepOptions.bIncludeHardPackageReferences = true;

FJsonArray FlaggedWaves;
int32 ScannedWaves = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundWave Wave = Cast<USoundWave>(Assets[Index].GetAsset());
	if (Wave == nullptr)
	{
		continue;
	}

	ScannedWaves += 1;
	if (Wave.NumChannels <= 1)
	{
		continue;
	}

	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Assets[Index].PackageName, DepOptions, Referencers);

	FJsonArray SpatialCues;
	for (int32 RefIdx = 0; RefIdx < Referencers.Num(); ++RefIdx)
	{
		TArray<FAssetData> RefAssets;
		IAssetRegistry::GetAssetsByPackageName(Referencers[RefIdx], RefAssets);
		for (int32 AssetIdx = 0; AssetIdx < RefAssets.Num(); ++AssetIdx)
		{
			USoundCue Cue = Cast<USoundCue>(RefAssets[AssetIdx].GetAsset());
			if (Cue != nullptr && (Cue.AttenuationSettings != nullptr || Cue.bOverrideAttenuation))
			{
				SpatialCues.AddString(Cue.GetPathName());
			}
		}
	}

	if (SpatialCues.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("wave", Wave.GetPathName());
		Entry.SetNumberField("numChannels", Wave.NumChannels);
		Entry.SetNumberField("durationSeconds", Wave.Duration);
		Entry.SetArrayField("spatialReferencers", SpatialCues);
		FlaggedWaves.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSfxWaves", ScannedWaves);
Report.SetNumberField("flaggedStereoIn3DCount", FlaggedWaves.Num());
Report.SetArrayField("flaggedWaves", FlaggedWaves);

if (FlaggedWaves.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} multi-channel SoundWaves used in 3D spatialized SoundCues.", FlaggedWaves.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Scanned {} SFX SoundWaves; flagged {} stereo-in-3D candidates.", ScannedWaves, FlaggedWaves.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
