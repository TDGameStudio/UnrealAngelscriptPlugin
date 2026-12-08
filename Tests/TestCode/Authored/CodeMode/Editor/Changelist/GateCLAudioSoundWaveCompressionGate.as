/**
 * @version v1
 * @summary Audits modified USoundWave assets in the active changelist for sample rate ceilings, SoundClass assignment, and streaming flags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * gate-cl-audio-sound-wave-compression-gate
 */
/**
 * @begin gate-cl-audio-sound-wave-compression-gate
 * @summary Inspects active changelist USoundWave assets to enforce 48kHz sample rate limits, SoundClass routing, and long-clip streaming.
 * @topic CodeMode
 */
int32 MaxSampleRateHz = 48000;
float MinStreamDurationSec = 10.0f;

TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

int32 AuditedWaves = 0;
FJsonArray Violations;

for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString PackageName;
	if (!FPackageName::TryConvertFilenameToLongPackageName(ChangelistFiles[FileIdx], PackageName))
	{
		continue;
	}

	TArray<FAssetData> Assets;
	IAssetRegistry::GetAssetsByPackageName(FName(PackageName), Assets);
	for (int32 AssetIdx = 0; AssetIdx < Assets.Num(); ++AssetIdx)
	{
		if (FString::Format("{}", Assets[AssetIdx].AssetClassPath.AssetName) != "SoundWave")
		{
			continue;
		}

		USoundWave Wave = Cast<USoundWave>(Assets[AssetIdx].GetAsset());
		if (Wave == nullptr)
		{
			continue;
		}

		AuditedWaves += 1;
		int32 SampleRate = Wave.GetSampleRateForCurrentPlatform();
		float Duration = Wave.GetDuration();
		bool bHasSoundClass = Wave.SoundClassObject != nullptr;
		bool bForceInline = Wave.LoadingBehavior == ESoundWaveLoadingBehavior::ForceInline;

		FJsonArray Issues;
		if (SampleRate > MaxSampleRateHz)
		{
			Issues.AddString(FString::Format("SampleRate {}Hz exceeds {}Hz ceiling", SampleRate, MaxSampleRateHz));
		}
		if (!bHasSoundClass)
		{
			Issues.AddString("Missing SoundClassObject assignment");
		}
		if (Duration >= MinStreamDurationSec && bForceInline)
		{
			Issues.AddString(FString::Format("Long audio clip ({}s) uses ForceInline instead of RetainOnLoad/LoadOnDemand", Duration));
		}

		if (Issues.Num() > 0)
		{
			FJsonObject Item;
			Item.SetStringField("packageName", PackageName);
			Item.SetNumberField("sampleRateHz", SampleRate);
			Item.SetNumberField("durationSeconds", Duration);
			Item.SetNumberField("numChannels", Wave.NumChannels);
			Item.SetArrayField("issues", Issues);
			Violations.AddObject(Item);
		}
	}
}

bool bGatePassed = Violations.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("auditedSoundWaves", AuditedWaves);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Audio changelist gate failed: {} of {} SoundWaves violated audio production policy.", Violations.Num(), AuditedWaves);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audio changelist gate passed for all {} SoundWave assets.", AuditedWaves);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
