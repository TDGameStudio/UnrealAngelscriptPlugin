/**
 * @version v1
 * @summary Validates SoundWave channel counts against Ambisonics flags and restricts surround beds to cinematics folders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * validate-sound-wave-channel-count-and-ambisonics-flags
 */
/**
 * @begin validate-sound-wave-channel-count-and-ambisonics-flags
 * @summary Checks bIsAmbisonics channel legality and flags 5.1 or 7.1 surround SoundWaves outside /Game/Audio/Cinematics.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray Violations;
int32 ScannedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundWave Wave = Cast<USoundWave>(Assets[Index].GetAsset());
	if (Wave == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	int32 Channels = Wave.NumChannels;
	FString AssetPath = Wave.GetPathName();

	if (Wave.bIsAmbisonics)
	{
		bool bValidOrder = (Channels == 4 || Channels == 9 || Channels == 16);
		if (!bValidOrder)
		{
			FJsonObject Entry;
			Entry.SetStringField("asset", AssetPath);
			Entry.SetNumberField("numChannels", Channels);
			Entry.SetStringField("issue", "InvalidAmbisonicsChannelCount");
			Violations.AddObject(Entry);
		}
	}
	else if (Channels >= 6 && !AssetPath.Contains("/Cinematics/"))
	{
		FJsonObject Entry;
		Entry.SetStringField("asset", AssetPath);
		Entry.SetNumberField("numChannels", Channels);
		Entry.SetStringField("issue", "SurroundWaveOutsideCinematics");
		Violations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSoundWaves", ScannedCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Validated channel counts and Ambisonics flags on {} SoundWaves; found {} issues.", ScannedCount, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
