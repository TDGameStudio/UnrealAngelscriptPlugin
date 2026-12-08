/**
 * @version v1
 * @summary Detects duplicate asset basenames residing in different /Game/ folders to prevent ambiguous short-name lookups and merge confusion.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * group-exact-asset-basename-clash-by-package
 */
/**
 * @begin group-exact-asset-basename-clash-by-package
 * @summary Groups /Game/ assets by AssetName via IAssetRegistry::GetAssetsByPath and reports every basename that appears in two or more distinct packages.
 * @topic CodeMode
 */
TArray<FAssetData> AllGameAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllGameAssets, true);

TMap<FName, int32> HeadIdxByAssetName;
TArray<int32> NextIdxByAsset;
NextIdxByAsset.SetNum(AllGameAssets.Num());
for (int32 Index = 0; Index < AllGameAssets.Num(); ++Index)
{
	NextIdxByAsset[Index] = -1;
}

for (int32 Index = 0; Index < AllGameAssets.Num(); ++Index)
{
	FName BaseName = AllGameAssets[Index].AssetName;
	int32 PrevHead = -1;
	if (HeadIdxByAssetName.Find(BaseName, PrevHead))
	{
		NextIdxByAsset[Index] = PrevHead;
	}
	HeadIdxByAssetName.Add(BaseName, Index);
}

FJsonArray DuplicateGroups;
int32 TotalConflictingAssets = 0;

TArray<FName> HeadIdxByAssetName_Keys;
HeadIdxByAssetName.GetKeys(HeadIdxByAssetName_Keys);
for (int32 HeadIdxByAssetName_Idx = 0; HeadIdxByAssetName_Idx < HeadIdxByAssetName_Keys.Num(); ++HeadIdxByAssetName_Idx)
{
	FName BaseName = HeadIdxByAssetName_Keys[HeadIdxByAssetName_Idx];
	int32 HeadIdx = 0;
	HeadIdxByAssetName.Find(BaseName, HeadIdx);
	TArray<FString> UniquePaths;
	int32 Cursor = HeadIdx;
	while (Cursor >= 0)
	{
		FString PkgPath = FString::Format("{}", AllGameAssets[Cursor].PackageName);
		if (!UniquePaths.Contains(PkgPath))
		{
			UniquePaths.Add(PkgPath);
		}
		Cursor = NextIdxByAsset[Cursor];
	}

	if (UniquePaths.Num() > 1)
	{
		TotalConflictingAssets += UniquePaths.Num();
		FJsonArray PathArray;
		for (int32 PathIdx = 0; PathIdx < UniquePaths.Num(); ++PathIdx)
		{
			PathArray.AddString(UniquePaths[PathIdx]);
		}

		FJsonObject Group;
		Group.SetStringField("assetName", FString::Format("{}", BaseName));
		Group.SetNumberField("occurrenceCount", UniquePaths.Num());
		Group.SetArrayField("packages", PathArray);
		DuplicateGroups.AddObject(Group);
	}
}

FJsonObject Report;
Report.SetNumberField("totalAssetsScanned", AllGameAssets.Num());
Report.SetNumberField("uniqueBasenames", HeadIdxByAssetName.Num());
Report.SetNumberField("duplicateBasenameGroups", DuplicateGroups.Num());
Report.SetNumberField("totalConflictingAssets", TotalConflictingAssets);
Report.SetArrayField("duplicateGroups", DuplicateGroups);

if (DuplicateGroups.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} duplicate asset basenames spanning {} packages.", DuplicateGroups.Num(), TotalConflictingAssets);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} /Game/ assets have globally unique basenames.", AllGameAssets.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
