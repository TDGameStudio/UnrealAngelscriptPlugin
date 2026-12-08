/**
 * @version v1
 * @summary Ranks the top-N highest fan-in hub packages across /Game/ by incoming referencer count to highlight high blast-radius shared assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * rank-high-fan-in-hub-packages
 */
/**
 * @begin rank-high-fan-in-hub-packages
 * @summary Computes incoming referencer counts via IAssetRegistry::GetReferencers and ranks the top 15 most-referenced hub packages under /Game/.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> GameAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), GameAssets, true);

TArray<FName> PackageList;
TArray<int32> RefCounts;
TSet<FName> Seen;

for (int32 Index = 0; Index < GameAssets.Num(); ++Index)
{
	FName PkgName = GameAssets[Index].PackageName;
	if (Seen.Contains(PkgName))
	{
		continue;
	}
	Seen.Add(PkgName);

	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(PkgName, DepOptions, Referencers);

	int32 ExternalRefs = 0;
	for (int32 RefIdx = 0; RefIdx < Referencers.Num(); ++RefIdx)
	{
		if (Referencers[RefIdx] != PkgName)
		{
			ExternalRefs += 1;
		}
	}

	if (ExternalRefs > 0)
	{
		PackageList.Add(PkgName);
		RefCounts.Add(ExternalRefs);
	}
}

const int32 TopLimit = 15;
FJsonArray TopHubs;
TSet<int32> SelectedIndices;

for (int32 Rank = 0; Rank < TopLimit && Rank < PackageList.Num(); ++Rank)
{
	int32 BestIdx = -1;
	int32 BestCount = -1;
	for (int32 Idx = 0; Idx < PackageList.Num(); ++Idx)
	{
		if (SelectedIndices.Contains(Idx))
		{
			continue;
		}
		if (RefCounts[Idx] > BestCount)
		{
			BestCount = RefCounts[Idx];
			BestIdx = Idx;
		}
	}

	if (BestIdx < 0)
	{
		break;
	}

	SelectedIndices.Add(BestIdx);
	FJsonObject HubObj;
	HubObj.SetNumberField("rank", Rank + 1);
	HubObj.SetStringField("packageName", FString::Format("{}", PackageList[BestIdx]));
	HubObj.SetNumberField("referencerCount", BestCount);
	TopHubs.AddObject(HubObj);
}

FJsonObject Report;
Report.SetNumberField("uniquePackagesEvaluated", Seen.Num());
Report.SetNumberField("packagesWithReferencers", PackageList.Num());
Report.SetArrayField("topHubs", TopHubs);

UE_LOGFMT(LogAngelscript, Log, "Ranked top {} fan-in hub packages out of {} scanned /Game/ packages.", TopHubs.Num(), Seen.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
