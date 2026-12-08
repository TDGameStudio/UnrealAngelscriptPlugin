/**
 * @version v1
 * @summary Aggregates SoundWave exclusive memory footprint per top-level audio folder and flags folders exceeding budget.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-sound-wave-memory-budget-by-folder
 */
/**
 * @begin check-sound-wave-memory-budget-by-folder
 * @summary Sums SoundWave resource bytes by /Game/Audio subfolder and flags categories above the 64 MB budget.
 * @topic CodeMode
 */
int64 FolderBudgetBytes = 64 * 1024 * 1024;
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

TMap<FString, int64> BytesByFolder;
TMap<FString, int32> CountByFolder;
int64 TotalBytes = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundWave Wave = Cast<USoundWave>(Assets[Index].GetAsset());
	if (Wave == nullptr)
	{
		continue;
	}

	FString PkgPath = FString::Format("{}", Assets[Index].PackagePath);
	FString CategoryFolder = PkgPath;
	int32 PrefixLen = 12; // "/Game/Audio/"
	if (PkgPath.Len() > PrefixLen)
	{
		FString Remainder = PkgPath.RightChop(PrefixLen);
		int32 SlashIdx = Remainder.Find("/");
		if (SlashIdx != INDEX_NONE)
		{
			CategoryFolder = "/Game/Audio/" + Remainder.Left(SlashIdx);
		}
	}

	int64 WaveBytes = Wave.GetResourceSizeBytes(EResourceSizeMode::Exclusive);
	TotalBytes += WaveBytes;

	int64 ExistingBytes = 0;
	if (BytesByFolder.Find(CategoryFolder, ExistingBytes))
	{
		BytesByFolder[CategoryFolder] = ExistingBytes + WaveBytes;
	}
	else
	{
		BytesByFolder.Add(CategoryFolder, WaveBytes);
	}

	int32 ExistingCount = 0;
	if (CountByFolder.Find(CategoryFolder, ExistingCount))
	{
		CountByFolder[CategoryFolder] = ExistingCount + 1;
	}
	else
	{
		CountByFolder.Add(CategoryFolder, 1);
	}
}

FJsonArray FolderSummaries;
int32 OverBudgetCount = 0;
for (auto& __Pair : BytesByFolder)
{
	auto Folder = __Pair.Key;
	auto FolderBytes = __Pair.Value;
	int32 WaveCount = 0;
	CountByFolder.Find(Folder, WaveCount);
	bool bOverBudget = FolderBytes > FolderBudgetBytes;
	if (bOverBudget)
	{
		OverBudgetCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("folder", Folder);
	Entry.SetNumberField("waveCount", WaveCount);
	Entry.SetNumberField("memoryMB", float(FolderBytes) / (1024.0 * 1024.0));
	Entry.SetBoolField("overBudget", bOverBudget);
	FolderSummaries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalMemoryMB", float(TotalBytes) / (1024.0 * 1024.0));
Report.SetNumberField("budgetMB", float(FolderBudgetBytes) / (1024.0 * 1024.0));
Report.SetNumberField("overBudgetFolderCount", OverBudgetCount);
Report.SetArrayField("folders", FolderSummaries);

UE_LOGFMT(LogAngelscript, Log, "Computed SoundWave memory across {} audio folders ({} over budget).", FolderSummaries.Num(), OverBudgetCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
