/**
 * @version v1
 * @summary Identifies unreferenced orphan UBehaviorTree assets across /Game using hard and soft AssetRegistry referencer queries.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-bt-unreferenced-orphan-behavior-trees
 */
/**
 * @begin check-bt-unreferenced-orphan-behavior-trees
 * @summary Queries IAssetRegistry::GetReferencers for every UBehaviorTree package under /Game to detect orphan trees not referenced by any AIController, DataAsset, DataTable, or parent BehaviorTree.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

FJsonArray OrphanTrees;
int32 TotalTrees = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (!Assets[Index].AssetClassPath.ToString().EndsWith(".BehaviorTree"))
	{
		continue;
	}

	TotalTrees += 1;
	FName PackageName = Assets[Index].PackageName;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(PackageName, RefOptions, Referencers);

	int32 ExternalRefCount = 0;
	for (int32 RIdx = 0; RIdx < Referencers.Num(); ++RIdx)
	{
		if (Referencers[RIdx] != PackageName)
		{
			ExternalRefCount += 1;
		}
	}

	if (ExternalRefCount == 0)
	{
		FJsonObject Item;
		Item.SetStringField("packageName", PackageName.ToString());
		Item.SetStringField("assetName", Assets[Index].AssetName.ToString());
		Item.SetStringField("objectPath", Assets[Index].GetObjectPathString());
		OrphanTrees.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalBehaviorTrees", TotalTrees);
Report.SetNumberField("orphanBehaviorTreeCount", OrphanTrees.Num());
Report.SetArrayField("orphanBehaviorTrees", OrphanTrees);

if (OrphanTrees.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} unreferenced orphan BehaviorTree assets out of {} scanned.", OrphanTrees.Num(), TotalTrees);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} BehaviorTree assets under /Game have at least one external referencer.", TotalTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
