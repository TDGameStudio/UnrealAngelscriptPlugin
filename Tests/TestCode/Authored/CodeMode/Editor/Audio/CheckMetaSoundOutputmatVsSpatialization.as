/**
 * @version v1
 * @summary Audits MetaSoundSource output channel format against 3D spatialization attenuation settings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * check-meta-sound-outputmat-vs-spatialization
 */
/**
 * @begin check-meta-sound-outputmat-vs-spatialization
 * @summary Flags Stereo or multi-channel MetaSoundSource assets that use 3D spatialized attenuation under /Game/Audio/SFX.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio/SFX"), Assets, true);

FJsonArray Mismatches;
int32 ScannedSources = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMetaSoundSource MetaSource = Cast<UMetaSoundSource>(Assets[Index].GetAsset());
	if (MetaSource == nullptr)
	{
		continue;
	}

	ScannedSources += 1;
	bool bSpatialized = false;
	if (MetaSource.AttenuationSettings != nullptr)
	{
		bSpatialized = MetaSource.AttenuationSettings.Attenuation.bSpatialize;
	}
	else if (MetaSource.bOverrideAttenuation)
	{
		bSpatialized = MetaSource.AttenuationOverrides.bSpatialize;
	}

	bool bIsNonMono = MetaSource.OutputFormat != EMetaSoundOutputAudioFormat::Mono;
	if (bSpatialized && bIsNonMono)
	{
		FJsonObject Entry;
		Entry.SetStringField("metaSound", MetaSource.GetPathName());
		Entry.SetStringField("outputFormat", FString::Format("{}", MetaSource.OutputFormat));
		Entry.SetBoolField("spatialized", bSpatialized);
		Entry.SetStringField("recommendation", "Switch OutputFormat to Mono for point-source 3D spatialized SFX.");
		Mismatches.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMetaSoundSources", ScannedSources);
Report.SetNumberField("formatMismatchCount", Mismatches.Num());
Report.SetArrayField("mismatches", Mismatches);

UE_LOGFMT(LogAngelscript, Log, "Checked output channel format vs spatialization on {} MetaSoundSources; flagged {} mismatches.", ScannedSources, Mismatches.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
