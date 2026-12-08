/**
 * @version v1
 * @summary Inventories all PrimaryDataAsset subclasses discovered in the AssetRegistry and reports instance counts per concrete DataAsset class.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-pda-class-hierarchy-coverage
 */
/**
 * @begin check-pda-class-hierarchy-coverage
 * @summary Expands derived class names of PrimaryDataAsset via IAssetRegistry::GetDerivedClassNames and counts registered /Game/ assets for each subclass.
 * @topic CodeMode
 */
TArray<FTopLevelAssetPath> BaseClasses;
BaseClasses.Add(FTopLevelAssetPath(FName("/Script/Engine"), FName("PrimaryDataAsset")));
TSet<FTopLevelAssetPath> ExcludedClasses;
TSet<FTopLevelAssetPath> DerivedClasses;
IAssetRegistry::GetDerivedClassNames(BaseClasses, ExcludedClasses, DerivedClasses);

FJsonArray SubclassStats;
int32 TotalInstances = 0;
int32 EmptySubclasses = 0;

for (FTopLevelAssetPath ClassPath : DerivedClasses)
{
	TArray<FAssetData> ClassAssets;
	IAssetRegistry::GetAssetsByClass(ClassPath, ClassAssets);

	int32 GameCount = 0;
	for (int32 Idx = 0; Idx < ClassAssets.Num(); ++Idx)
	{
		FString PkgStr = FString::Format("{}", ClassAssets[Idx].PackageName);
		if (PkgStr.StartsWith("/Game/"))
		{
			GameCount += 1;
		}
	}

	TotalInstances += GameCount;
	if (GameCount == 0)
	{
		EmptySubclasses += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("classPath", ClassPath.ToString());
	Entry.SetNumberField("gameInstanceCount", GameCount);
	SubclassStats.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("derivedSubclassCount", DerivedClasses.Num());
Report.SetNumberField("totalGameInstances", TotalInstances);
Report.SetNumberField("zeroInstanceSubclasses", EmptySubclasses);
Report.SetArrayField("subclasses", SubclassStats);

UE_LOGFMT(LogAngelscript, Log, "PrimaryDataAsset census found {} subclasses with {} total /Game/ instances ({} unused).", DerivedClasses.Num(), TotalInstances, EmptySubclasses);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
