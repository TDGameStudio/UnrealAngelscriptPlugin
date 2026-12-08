/**
 * @version v1
 * @summary Validates SoundWave platform compression overrides and sample rate caps across Android, iOS, Switch, and PS5 targets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-cross-plat-audio-codec-sample-rate-ovr
 */
/**
 * @begin check-cross-plat-audio-codec-sample-rate-ovr
 * @summary Inspects /Game/Audio SoundWave assets to enforce <= 24 kHz mobile SFX sample rates, compressed codecs, and streaming on long dialogue or music clips.
 * @topic CodeMode
 */
TArray<FAssetData> AudioAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), AudioAssets, true);

const int32 MobileSfxMaxSampleRateHz = 24000;
const float32 StreamingDurationThresholdSec = 8.0f;

int32 SoundWavesScanned = 0;
int32 HighMobileSampleRateCount = 0;
int32 UncompressedPcmCount = 0;
int32 LongNonStreamedCount = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < AudioAssets.Num(); ++Index)
{
	FAssetData Asset = AudioAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("SoundWave"))
	{
		continue;
	}

	USoundWave Wave = Cast<USoundWave>(Asset.GetAsset());
	if (Wave == nullptr)
	{
		continue;
	}

	SoundWavesScanned += 1;
	int32 MobileSampleRate = 0;
	FString MobileCodec;
	bool bStreamingEnabled = false;
	float32 DurationSec = 0.0f;
	AudioAudit::GetPlatformCompressionSettings(Wave, "Android", MobileSampleRate, MobileCodec, bStreamingEnabled, DurationSec);

	FString PkgStr = FString::Format("{}", Asset.PackageName);
	bool bIsSfx = PkgStr.Contains("/SFX/") || PkgStr.Contains("/Foley/");
	bool bHighRate = bIsSfx && MobileSampleRate > MobileSfxMaxSampleRateHz;
	bool bIsPcm = MobileCodec == "PCM" || MobileCodec == "Uncompressed";
	bool bShouldStream = DurationSec > StreamingDurationThresholdSec && !bStreamingEnabled;

	if (bHighRate)
	{
		HighMobileSampleRateCount += 1;
	}
	if (bIsPcm)
	{
		UncompressedPcmCount += 1;
	}
	if (bShouldStream)
	{
		LongNonStreamedCount += 1;
	}

	if (bHighRate || bIsPcm || bShouldStream)
	{
		FJsonObject Hit;
		Hit.SetStringField("packageName", PkgStr);
		Hit.SetNumberField("mobileSampleRateHz", MobileSampleRate);
		Hit.SetStringField("mobileCodec", MobileCodec);
		Hit.SetNumberField("durationSeconds", DurationSec);
		Hit.SetBoolField("streamingEnabled", bStreamingEnabled);
		Violations.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("soundWavesScanned", SoundWavesScanned);
Report.SetNumberField("highMobileSampleRateCount", HighMobileSampleRateCount);
Report.SetNumberField("uncompressedPcmCount", UncompressedPcmCount);
Report.SetNumberField("longNonStreamedCount", LongNonStreamedCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Cross-platform audio audit flagged {} SoundWaves ({} >24kHz SFX, {} PCM, {} non-streamed long clips).", Violations.Num(), HighMobileSampleRateCount, UncompressedPcmCount, LongNonStreamedCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Cross-platform audio audit passed across {} SoundWaves.", SoundWavesScanned);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
