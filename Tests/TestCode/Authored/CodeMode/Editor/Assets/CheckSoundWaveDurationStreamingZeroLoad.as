/**
 * @version v1
 * @summary Performs a zero-load audit of SoundWave AssetRegistry tags to flag long multi-channel audio assets and high sample-rate cues.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * check-sound-wave-duration-streaming-zero-load
 */
/**
 * @begin check-sound-wave-duration-streaming-zero-load
 * @summary Inspects Duration, NumChannels, and SampleRate AssetRegistry tags on /Game/Audio/ SoundWaves to detect long stereo files needing streaming review.
 * @topic CodeMode
 */
TArray<FAssetData> AudioAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), AudioAssets, true);

const float64 LongDurationSeconds = 10.0;
const int32 MaxStandardSampleRate = 48000;
int32 SoundWavesScanned = 0;
float64 TotalDurationSeconds = 0.0;
FJsonArray StreamingCandidates;

for (int32 Index = 0; Index < AudioAssets.Num(); ++Index)
{
	FAssetData Asset = AudioAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("SoundWave"))
	{
		continue;
	}

	SoundWavesScanned += 1;

	FString DurationStr;
	FString ChannelsStr;
	FString SampleRateStr;
	IAssetRegistry::GetAssetTagValue(Asset, FName("Duration"), DurationStr);
	IAssetRegistry::GetAssetTagValue(Asset, FName("NumChannels"), ChannelsStr);
	IAssetRegistry::GetAssetTagValue(Asset, FName("SampleRate"), SampleRateStr);

	float64 Duration = String::Conv_StringToDouble(DurationStr);
	int32 Channels = String::Conv_StringToInt(ChannelsStr);
	int32 SampleRate = String::Conv_StringToInt(SampleRateStr);
	TotalDurationSeconds += Duration;

	bool bLongMultiChannel = Duration >= LongDurationSeconds && Channels >= 2;
	bool bOversampled = SampleRate > MaxStandardSampleRate;

	if (bLongMultiChannel || bOversampled)
	{
		FJsonObject Candidate;
		Candidate.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Candidate.SetNumberField("durationSeconds", Duration);
		Candidate.SetNumberField("numChannels", Channels);
		Candidate.SetNumberField("sampleRate", SampleRate);
		Candidate.SetBoolField("longMultiChannel", bLongMultiChannel);
		Candidate.SetBoolField("oversampled", bOversampled);
		StreamingCandidates.AddObject(Candidate);
	}
}

FJsonObject Report;
Report.SetNumberField("soundWavesScanned", SoundWavesScanned);
Report.SetNumberField("totalDurationSeconds", TotalDurationSeconds);
Report.SetNumberField("flaggedCount", StreamingCandidates.Num());
Report.SetArrayField("streamingCandidates", StreamingCandidates);

UE_LOGFMT(LogAngelscript, Log, "Zero-load audio audit scanned {} SoundWaves ({}s total) and flagged {} cues.", SoundWavesScanned, TotalDurationSeconds, StreamingCandidates.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
