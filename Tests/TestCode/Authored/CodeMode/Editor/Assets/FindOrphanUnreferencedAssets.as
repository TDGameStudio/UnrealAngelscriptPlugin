/**
 * @version v1
 * @summary Identifies unreferenced orphan assets under /Game/Art/ and /Game/Audio/ while excluding maps and primary data assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * find-orphan-unreferenced-assets
 */
/**
 * @begin find-orphan-unreferenced-assets
 * @summary Queries IAssetRegistry::GetReferencers for art and audio packages and lists assets with zero incoming references as cleanup candidates.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> CandidateAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art"), CandidateAssets, true);

TArray<FAssetData> AudioAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), AudioAssets, true);
for (int32 AudioIdx = 0; AudioIdx < AudioAssets.Num(); ++AudioIdx)
{
	CandidateAssets.Add(AudioAssets[AudioIdx]);
}

FJsonArray OrphanAssets;
int32 SkippedRootClasses = 0;
int32 ReferencedCount = 0;

for (int32 Index = 0; Index < CandidateAssets.Num(); ++Index)
{
	FAssetData Asset = CandidateAssets[Index];
	FString ClassPathStr = Asset.AssetClassPath.ToString();
	int32 DotIdx = ClassPathStr.Find(".", ESearchCase::IgnoreCase, ESearchDir::FromEnd);
	FString ClassName = ClassPathStr;
	if (DotIdx >= 0) { ClassName = ClassPathStr.Mid(DotIdx + 1); }
	if (ClassName == "World" || ClassName == "PrimaryDataAsset")
	{
		SkippedRootClasses += 1;
		continue;
	}

	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Asset.PackageName, DepOptions, Referencers);

	int32 ExternalRefCount = 0;
	for (int32 RefIdx = 0; RefIdx < Referencers.Num(); ++RefIdx)
	{
		if (Referencers[RefIdx] != Asset.PackageName)
		{
			ExternalRefCount += 1;
		}
	}

	if (ExternalRefCount == 0)
	{
		FJsonObject Orphan;
		Orphan.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Orphan.SetStringField("assetName", FString::Format("{}", Asset.AssetName));
		Orphan.SetStringField("assetClass", ClassName);
		OrphanAssets.AddObject(Orphan);
	}
	else
	{
		ReferencedCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalInspected", CandidateAssets.Num());
Report.SetNumberField("referencedCount", ReferencedCount);
Report.SetNumberField("skippedRootClasses", SkippedRootClasses);
Report.SetNumberField("orphanCount", OrphanAssets.Num());
Report.SetArrayField("orphans", OrphanAssets);

UE_LOGFMT(LogAngelscript, Log, "Orphan audit inspected {} assets and found {} unreferenced candidates.", CandidateAssets.Num(), OrphanAssets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
