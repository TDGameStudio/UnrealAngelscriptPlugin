/**
 * @version v1
 * @summary Enforces standardized SoundWave compression quality targets per audio folder category.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * enforce-sound-wave-compression-quality-by-category
 */
/**
 * @begin enforce-sound-wave-compression-quality-by-category
 * @summary Applies category-based CompressionQuality settings to SoundWaves under Music, Dialogue, UI, and SFX folders.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray UpdatedWaves;
int32 ScannedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundWave Wave = Cast<USoundWave>(Assets[Index].GetAsset());
	if (Wave == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	FString AssetPath = Wave.GetPathName();
	int32 TargetQuality = 40;
	FString Category = "SFX";

	if (AssetPath.Contains("/Music/"))
	{
		TargetQuality = 80;
		Category = "Music";
	}
	else if (AssetPath.Contains("/Dialogue/"))
	{
		TargetQuality = 60;
		Category = "Dialogue";
	}
	else if (AssetPath.Contains("/UI/"))
	{
		TargetQuality = 50;
		Category = "UI";
	}

	int32 PreviousQuality = Wave.CompressionQuality;
	if (PreviousQuality == TargetQuality)
	{
		continue;
	}

	Wave.Modify();
	Wave.CompressionQuality = TargetQuality;
	Wave.PostEditChange();

	FJsonObject Entry;
	Entry.SetStringField("asset", AssetPath);
	Entry.SetStringField("category", Category);
	Entry.SetNumberField("previousQuality", PreviousQuality);
	Entry.SetNumberField("newQuality", TargetQuality);
	UpdatedWaves.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedSoundWaves", ScannedCount);
Report.SetNumberField("updatedCount", UpdatedWaves.Num());
Report.SetArrayField("updatedWaves", UpdatedWaves);

UE_LOGFMT(LogAngelscript, Log, "Standardized compression quality on {} of {} SoundWave assets.", UpdatedWaves.Num(), ScannedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
