/**
 * @version v1
 * @summary Locates unreferenced orphan UBlackboardData assets under /Game that have zero hard or soft AssetRegistry referencers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-bb-unreferenced-orphan-blackboards
 */
/**
 * @begin check-bb-unreferenced-orphan-blackboards
 * @summary Queries IAssetRegistry::GetReferencers for every UBlackboardData package under /Game to identify unused Blackboards not assigned to any BehaviorTree, child Blackboard, or AIController.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game", Assets, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

FJsonArray OrphanBlackboards;
int32 TotalBlackboards = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (!Assets[Index].AssetClassPath.ToString().EndsWith(".BlackboardData"))
	{
		continue;
	}

	TotalBlackboards += 1;
	FName PackageName = Assets[Index].PackageName;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(PackageName, RefOptions, Referencers);

	int32 ExternalRefs = 0;
	for (int32 RIdx = 0; RIdx < Referencers.Num(); ++RIdx)
	{
		if (Referencers[RIdx] != PackageName)
		{
			ExternalRefs += 1;
		}
	}

	if (ExternalRefs == 0)
	{
		FJsonObject Item;
		Item.SetStringField("packageName", PackageName.ToString());
		Item.SetStringField("assetName", Assets[Index].AssetName.ToString());
		Item.SetStringField("objectPath", Assets[Index].GetObjectPathString());
		OrphanBlackboards.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalBlackboards", TotalBlackboards);
Report.SetNumberField("orphanBlackboardCount", OrphanBlackboards.Num());
Report.SetArrayField("orphanBlackboards", OrphanBlackboards);

if (OrphanBlackboards.Num() > 0)
{
	Warning(f"Detected {OrphanBlackboards.Num()} unreferenced orphan UBlackboardData assets out of {TotalBlackboards} scanned.");
}
else
{
	Log(f"All {TotalBlackboards} UBlackboardData assets under /Game have external referencers.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
