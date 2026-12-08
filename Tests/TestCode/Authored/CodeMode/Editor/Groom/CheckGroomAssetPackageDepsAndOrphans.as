/**
 * @version v1
 * @summary Audits UGroomAsset packages in the AssetRegistry to detect unreferenced orphan grooms and missing binding asset referencers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-groom-asset-package-deps-and-orphans
 */
/**
 * @begin check-groom-asset-package-deps-and-orphans
 * @summary Queries AssetRegistry referencers and dependencies for all project UGroomAsset files to locate unused grooms and count binding asset coverage.
 * @topic CodeMode
 */
TArray<FAssetData> GroomAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/HairStrandsCore"), FName("GroomAsset")), GroomAssets);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeSoftPackageReferences = true;
RefOptions.bIncludeHardPackageReferences = true;

FJsonArray OrphanGrooms;
int32 InspectedGrooms = 0;
int32 TotalReferencers = 0;
int32 TotalDependencies = 0;

for (int32 Index = 0; Index < GroomAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", GroomAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	InspectedGrooms += 1;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(GroomAssets[Index].PackageName, RefOptions, Referencers);
	TArray<FName> Dependencies;
	IAssetRegistry::GetDependencies(GroomAssets[Index].PackageName, RefOptions, Dependencies);

	TotalReferencers += Referencers.Num();
	TotalDependencies += Dependencies.Num();

	if (Referencers.Num() == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("packageName", PackageStr);
		Entry.SetStringField("assetName", FString::Format("{}", GroomAssets[Index].AssetName));
		Entry.SetNumberField("dependencyCount", Dependencies.Num());
		OrphanGrooms.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedGrooms", InspectedGrooms);
Report.SetNumberField("totalReferencers", TotalReferencers);
Report.SetNumberField("totalDependencies", TotalDependencies);
Report.SetNumberField("orphanGroomCount", OrphanGrooms.Num());
Report.SetArrayField("orphanGrooms", OrphanGrooms);

if (OrphanGrooms.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} unreferenced UGroomAsset packages out of {} inspected.", OrphanGrooms.Num(), InspectedGrooms);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UGroomAsset packages have active referencers ({} total links).", InspectedGrooms, TotalReferencers);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
