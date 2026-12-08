/**
 * @version v1
 * @summary Finds orphaned SoundWave assets under /Game/Audio that have zero hard or soft package referencers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * find-orphaned-unreferenced-sound-waves
 */
/**
 * @begin find-orphaned-unreferenced-sound-waves
 * @summary Queries AssetRegistry referencers for SoundWave packages and reports unreferenced cleanup candidates.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;
RefOptions.bIncludeSearchableNames = true;

FJsonArray OrphanedWaves;
int32 TotalSoundWaves = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (!Assets[Index].AssetClassPath.ToString().EndsWith(".SoundWave"))
	{
		continue;
	}

	TotalSoundWaves += 1;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Assets[Index].PackageName, RefOptions, Referencers);

	if (Referencers.Num() == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("packageName", FString::Format("{}", Assets[Index].PackageName));
		Entry.SetStringField("assetName", FString::Format("{}", Assets[Index].AssetName));
		Entry.SetStringField("packagePath", FString::Format("{}", Assets[Index].PackagePath));
		OrphanedWaves.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("totalSoundWaves", TotalSoundWaves);
Report.SetNumberField("orphanedCount", OrphanedWaves.Num());
Report.SetArrayField("orphanedWaves", OrphanedWaves);

UE_LOGFMT(LogAngelscript, Log, "Found {} unreferenced SoundWave assets out of {} total under /Game/Audio.", OrphanedWaves.Num(), TotalSoundWaves);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
