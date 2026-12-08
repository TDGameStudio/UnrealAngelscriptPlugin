/**
 * @version v1
 * @summary Cross-references every UBlackboardData asset against all referencing UBehaviorTree assets to detect unused Blackboard keys.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BlackboardInspect
 *
 * check-bb-unused-keys-across-referencing-b-ts
 */
/**
 * @begin check-bb-unused-keys-across-referencing-b-ts
 * @summary Finds all UBehaviorTree referencers for each UBlackboardData via IAssetRegistry::GetReferencers and reports keys never selected by any BT node.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

FJsonArray UnusedKeyReports;
int32 ScannedBlackboards = 0;
int32 TotalUnusedKeys = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("BlackboardData"))
	{
		continue;
	}

	UBlackboardData BB = Cast<UBlackboardData>(Assets[Index].GetAsset());
	if (BB == nullptr)
	{
		continue;
	}

	ScannedBlackboards += 1;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Assets[Index].PackageName, RefOptions, Referencers);

	TMap<FName, bool> UsedKeys;
	int32 ReferencingBTCount = 0;
	for (int32 RIdx = 0; RIdx < Referencers.Num(); ++RIdx)
	{
		TArray<FAssetData> RefAssets;
		IAssetRegistry::GetAssetsByPackageName(Referencers[RIdx], RefAssets);
		for (int32 AIdx = 0; AIdx < RefAssets.Num(); ++AIdx)
		{
			if (RefAssets[AIdx].AssetClassPath.AssetName != FName("BehaviorTree"))
			{
				continue;
			}

			UBehaviorTree Tree = Cast<UBehaviorTree>(RefAssets[AIdx].GetAsset());
			if (Tree == nullptr)
			{
				continue;
			}

			ReferencingBTCount += 1;
			TArray<FName> SelectedNames;
			BehaviorTreeAudit::CollectReferencedBlackboardKeys(Tree, SelectedNames);
			for (int32 KIdx = 0; KIdx < SelectedNames.Num(); ++KIdx)
			{
				UsedKeys.Add(SelectedNames[KIdx], true);
			}
		}
	}

	if (ReferencingBTCount == 0)
	{
		continue;
	}

	FJsonArray UnusedInBB;
	for (int32 KeyIdx = 0; KeyIdx < BB.Keys.Num(); ++KeyIdx)
	{
		FName KeyName = BB.Keys[KeyIdx].EntryName;
		bool bUsed = false;
		if (!UsedKeys.Find(KeyName, bUsed))
		{
			TotalUnusedKeys += 1;
			UnusedInBB.AddString(KeyName.ToString());
		}
	}

	if (UnusedInBB.Num() > 0)
	{
		FJsonObject Item;
		Item.SetStringField("blackboardPath", BB.GetPathName());
		Item.SetNumberField("referencingBehaviorTrees", ReferencingBTCount);
		Item.SetNumberField("definedKeyCount", BB.Keys.Num());
		Item.SetNumberField("unusedKeyCount", UnusedInBB.Num());
		Item.SetArrayField("unusedKeys", UnusedInBB);
		UnusedKeyReports.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlackboards", ScannedBlackboards);
Report.SetNumberField("totalUnusedKeys", TotalUnusedKeys);
Report.SetNumberField("affectedBlackboards", UnusedKeyReports.Num());
Report.SetArrayField("reports", UnusedKeyReports);

if (TotalUnusedKeys > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} unused Blackboard keys across {} of {} UBlackboardData assets.", TotalUnusedKeys, UnusedKeyReports.Num(), ScannedBlackboards);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All keys across {} UBlackboardData assets are referenced by at least one BehaviorTree.", ScannedBlackboards);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
