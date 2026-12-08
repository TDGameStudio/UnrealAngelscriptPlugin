/**
 * @version v1
 * @summary Audits MetaSound literal WaveAsset defaults for broken object paths or oversized retained audio references.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * check-meta-sound-wave-asset-hard-references
 */
/**
 * @begin check-meta-sound-wave-asset-hard-references
 * @summary Inspects WaveAsset input defaults across MetaSoundSource documents to flag missing or oversized embedded waves.
 * @topic CodeMode
 */
int64 MaxEmbeddedWaveBytes = 4 * 1024 * 1024;
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray FlaggedRefs;
int32 ScannedSources = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMetaSoundSource MetaSource = Cast<UMetaSoundSource>(Assets[Index].GetAsset());
	if (MetaSource == nullptr)
	{
		continue;
	}

	ScannedSources += 1;
	TArray<USoundWave> ReferencedWaves;
	AudioAudit::CollectMetaSoundWaveLiterals(MetaSource, ReferencedWaves);

	for (int32 WaveIdx = 0; WaveIdx < ReferencedWaves.Num(); ++WaveIdx)
	{
		USoundWave Wave = ReferencedWaves[WaveIdx];
		if (Wave == nullptr)
		{
			FJsonObject Entry;
			Entry.SetStringField("metaSound", MetaSource.GetPathName());
			Entry.SetStringField("issue", "NullWaveAssetLiteral");
			FlaggedRefs.AddObject(Entry);
			continue;
		}

		int64 Bytes = Wave.GetResourceSizeBytes(EResourceSizeMode::Exclusive);
		if (Bytes > MaxEmbeddedWaveBytes && Wave.LoadingBehavior == ESoundWaveLoadingBehavior::RetainOnLoad)
		{
			FJsonObject Entry;
			Entry.SetStringField("metaSound", MetaSource.GetPathName());
			Entry.SetStringField("wave", Wave.GetPathName());
			Entry.SetNumberField("waveMemoryMB", float(Bytes) / (1024.0 * 1024.0));
			Entry.SetStringField("issue", "OversizedRetainedWaveInMetaSound");
			FlaggedRefs.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMetaSoundSources", ScannedSources);
Report.SetNumberField("flaggedReferenceCount", FlaggedRefs.Num());
Report.SetArrayField("flaggedReferences", FlaggedRefs);

UE_LOGFMT(LogAngelscript, Log, "Audited WaveAsset literals across {} MetaSoundSources; flagged {} broken or oversized references.", ScannedSources, FlaggedRefs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
