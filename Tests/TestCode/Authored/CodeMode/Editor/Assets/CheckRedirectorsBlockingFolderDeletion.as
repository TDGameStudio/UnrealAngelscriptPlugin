/**
 * @version v1
 * @summary Identify legacy content folders that appear empty to artists but still contain hidden UObjectRedirector packages blocking folder deletion.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-redirectors-blocking-folder-deletion
 */
/**
 * @begin check-redirectors-blocking-folder-deletion
 * @summary Inspect /Game/Legacy subdirectories to find folders containing only UObjectRedirector assets and zero normal assets.
 * @topic CodeMode
 */
TArray<FAssetData> LegacyAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Legacy"), LegacyAssets, true, true);

FTopLevelAssetPath RedirectorClassPath("/Script/CoreUObject.ObjectRedirector");
TMap<FString, int32> NormalAssetCounts;
TMap<FString, int32> RedirectorCounts;

for (int32 Index = 0; Index < LegacyAssets.Num(); ++Index)
{
	FAssetData Asset = LegacyAssets[Index];
	FString Folder = FString::Format("{}", Asset.PackagePath);

	if (Asset.AssetClassPath == RedirectorClassPath)
	{
		int32 Count = 0;
		RedirectorCounts.Find(Folder, Count);
		RedirectorCounts.Add(Folder, Count + 1);
	}
	else
	{
		int32 Count = 0;
		NormalAssetCounts.Find(Folder, Count);
		NormalAssetCounts.Add(Folder, Count + 1);
	}
}

FJsonArray BlockedFolders;
TArray<FString> RedirectorCounts_Keys;
RedirectorCounts.GetKeys(RedirectorCounts_Keys);
for (int32 RedirectorCounts_Idx = 0; RedirectorCounts_Idx < RedirectorCounts_Keys.Num(); ++RedirectorCounts_Idx)
{
	FString MapKey = RedirectorCounts_Keys[RedirectorCounts_Idx];
	int32 MapValue = 0;
	RedirectorCounts.Find(MapKey, MapValue);
	int32 NormalCount = 0;
	NormalAssetCounts.Find(MapKey, NormalCount);
	if (NormalCount == 0 && MapValue > 0)
	{
		FJsonObject FolderInfo;
		FolderInfo.SetStringField("folder", MapKey);
		FolderInfo.SetNumberField("blockingRedirectorCount", MapValue);
		BlockedFolders.AddObject(FolderInfo);
		UE_LOGFMT(LogAngelscript, Warning, "Folder {} is blocked from deletion by {} redirector(s).", MapKey, MapValue);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedLegacyAssets", LegacyAssets.Num());
Report.SetNumberField("blockedFolderCount", BlockedFolders.Num());
Report.SetArrayField("blockedFolders", BlockedFolders);

UE_LOGFMT(LogAngelscript, Log, "Detected {} legacy folders containing only redirectors.", BlockedFolders.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
