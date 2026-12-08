/**
 * @version v1
 * @summary AssetBundleData host API observes merged from Bindings leftovers.
 * @topic Unreal
 * @topic AssetBundleData
 *
 * entry
 * add-bundle-asset
 * set-bundle-assets
 * find-entry
 */
/**
 * @begin entry
 * @summary not own assets until paths are added on FAssetBundleData.
 * @topic Unreal
 */
/**
 * @function ObserveEntryNominal
 * @summary not own assets until paths are added on FAssetBundleData.
 * @covers AssetBundleData.entry
 * @inputs AssetBundleData values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveEntryNominal()
{
	FAssetBundleEntry Entry(FName("Bundle"));
	FAssetBundleEntry NoneEntry(NAME_None);
	FAssetBundleEntry DefaultEntry;
	return Entry.BundleName == FName("Bundle") &&
		Entry.AssetPaths.Num() == 0 &&
		NoneEntry.BundleName == NAME_None &&
		DefaultEntry.BundleName == NAME_None;
}
/** @end */
/**
 * @begin add-bundle-asset
 * @summary source TArray.
 * @topic Unreal
 */
/**
 * @function ObserveAddBundleAssetNominal
 * @summary source TArray.
 * @covers AssetBundleData.add-bundle-asset
 * @inputs AssetBundleData values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveAddBundleAssetNominal()
{
	FAssetBundleData Data;
	FTopLevelAssetPath AssetPath(FName("/Game/Test"), FName("Asset"));
	FAssetBundleEntry Before;
	bool bBeforeFound = Data.FindEntry(FName("Bundle"), Before);

	Data.AddBundleAsset(FName("Bundle"), AssetPath);
	FAssetBundleEntry AfterFirst;
	bool bAfterFirst = Data.FindEntry(FName("Bundle"), AfterFirst);

	Data.AddBundleAsset(FName("Bundle"), AssetPath);
	FAssetBundleEntry AfterRepeat;
	bool bAfterRepeat = Data.FindEntry(FName("Bundle"), AfterRepeat);

	FTopLevelAssetPath OtherPath(FName("/Game/Test"), FName("Other"));
	Data.AddBundleAsset(FName("OtherBundle"), OtherPath);
	FAssetBundleEntry OtherEntry;
	bool bOtherFound = Data.FindEntry(FName("OtherBundle"), OtherEntry);

	return !bBeforeFound &&
		bAfterFirst &&
		AfterFirst.BundleName == FName("Bundle") &&
		AfterFirst.AssetPaths.Num() >= 1 &&
		bAfterRepeat &&
		AfterRepeat.BundleName == FName("Bundle") &&
		bOtherFound &&
		OtherEntry.BundleName == FName("OtherBundle");
}
/** @end */
/**
 * @begin set-bundle-assets
 * @summary source TArray.
 * @topic Unreal
 */
/**
 * @function ObserveSetBundleAssetsNominal
 * @summary source TArray.
 * @covers AssetBundleData.set-bundle-assets
 * @inputs AssetBundleData values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSetBundleAssetsNominal()
{
	FAssetBundleData Data;
	FTopLevelAssetPath First(FName("/Game/Test"), FName("A"));
	Data.AddBundleAsset(FName("Bundle"), First);

	TArray<FTopLevelAssetPath> Paths;
	Paths.Add(FTopLevelAssetPath(FName("/Game/Test"), FName("A")));
	Paths.Add(FTopLevelAssetPath(FName("/Game/Test"), FName("B")));
	Data.SetBundleAssets(FName("Bundle"), Paths);

	FAssetBundleEntry Replaced;
	bool bReplacedFound = Data.FindEntry(FName("Bundle"), Replaced);
	int32 ReplacedCount = Replaced.AssetPaths.Num();

	TArray<FTopLevelAssetPath> EmptyPaths;
	Data.SetBundleAssets(FName("Bundle"), EmptyPaths);
	FAssetBundleEntry Cleared;
	bool bClearedFound = Data.FindEntry(FName("Bundle"), Cleared);
	int32 ClearedCount = Cleared.AssetPaths.Num();

	Data.SetBundleAssets(FName("Bundle"), EmptyPaths);
	FAssetBundleEntry Repeated;
	bool bRepeatedFound = Data.FindEntry(FName("Bundle"), Repeated);

	return bReplacedFound &&
		Replaced.BundleName == FName("Bundle") &&
		ReplacedCount == 2 &&
		bClearedFound &&
		Cleared.BundleName == FName("Bundle") &&
		ClearedCount == 0 &&
		bRepeatedFound &&
		Repeated.BundleName == FName("Bundle");
}
/** @end */
/**
 * @begin find-entry
 * @summary change the receiver.
 * @topic Unreal
 */
/**
 * @function ObserveFindEntryNominal
 * @summary change the receiver.
 * @covers AssetBundleData.find-entry
 * @inputs AssetBundleData values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveFindEntryNominal()
{
	FAssetBundleData Empty;
	FAssetBundleEntry EmptyOut;
	FName EmptyOutBefore = EmptyOut.BundleName;
	bool bEmptyFound = Empty.FindEntry(FName("Bundle"), EmptyOut);
	bool bEmptyUnchanged = EmptyOut.BundleName == EmptyOutBefore;

	FAssetBundleData Data;
	FTopLevelAssetPath AssetPath(FName("/Game/Test"), FName("Asset"));
	Data.AddBundleAsset(FName("Bundle"), AssetPath);

	FAssetBundleEntry OutEntry;
	FName OutBefore = OutEntry.BundleName;
	bool bFound = Data.FindEntry(FName("Bundle"), OutEntry);
	bool bCopyWroteBundle = bFound && OutEntry.BundleName == FName("Bundle");
	bool bOutChangedFromDefault = OutEntry.BundleName != OutBefore;

	FName CopiedName = OutEntry.BundleName;
	OutEntry.BundleName = FName("Mutated");
	FAssetBundleEntry Second;
	bool bFoundAgain = Data.FindEntry(FName("Bundle"), Second);
	bool bCopyIndependent = bFoundAgain && Second.BundleName == FName("Bundle") && CopiedName == FName("Bundle");

	FAssetBundleEntry MissingOut;
	FName MissingBefore = MissingOut.BundleName;
	bool bMissingFound = Data.FindEntry(FName("Missing"), MissingOut);
	bool bMissingUnchanged = !bMissingFound && MissingOut.BundleName == MissingBefore;

	FAssetBundleEntry NoneOut;
	bool bNoneFound = Data.FindEntry(NAME_None, NoneOut);

	return !bEmptyFound &&
		bEmptyUnchanged &&
		bCopyWroteBundle &&
		bOutChangedFromDefault &&
		bCopyIndependent &&
		bMissingUnchanged &&
		!bNoneFound;
}
/** @end */
