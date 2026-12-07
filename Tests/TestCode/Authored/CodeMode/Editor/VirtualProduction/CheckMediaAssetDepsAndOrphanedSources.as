/**
 * @version v1
 * @summary Audits FileMediaSource and ImgMediaSource assets via AssetRegistry referencers to identify orphaned media sources.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-media-asset-deps-and-orphaned-sources
 */
/**
 * @begin check-media-asset-deps-and-orphaned-sources
 * @summary Queries AssetRegistry referencers for all project FileMediaSource and ImgMediaSource assets to surface unused video and image sequence assets.
 * @topic CodeMode
 */
TArray<FAssetData> FileMediaAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/MediaAssets", n"FileMediaSource"), FileMediaAssets);

TArray<FAssetData> ImgMediaAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/ImgMedia", n"ImgMediaSource"), ImgMediaAssets);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

FJsonArray OrphanSources;
int32 InspectedFileSources = 0;
int32 InspectedImgSources = 0;

for (int32 Index = 0; Index < FileMediaAssets.Num(); ++Index)
{
	FString PackageStr = f"{FileMediaAssets[Index].PackageName}";
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	InspectedFileSources += 1;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(FileMediaAssets[Index].PackageName, RefOptions, Referencers);
	if (Referencers.Num() == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("packageName", PackageStr);
		Entry.SetStringField("sourceClass", "FileMediaSource");
		OrphanSources.AddObject(Entry);
	}
}

for (int32 Index = 0; Index < ImgMediaAssets.Num(); ++Index)
{
	FString PackageStr = f"{ImgMediaAssets[Index].PackageName}";
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	InspectedImgSources += 1;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(ImgMediaAssets[Index].PackageName, RefOptions, Referencers);
	if (Referencers.Num() == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("packageName", PackageStr);
		Entry.SetStringField("sourceClass", "ImgMediaSource");
		OrphanSources.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedFileMediaSources", InspectedFileSources);
Report.SetNumberField("inspectedImgMediaSources", InspectedImgSources);
Report.SetNumberField("orphanSourceCount", OrphanSources.Num());
Report.SetArrayField("orphanSources", OrphanSources);

if (OrphanSources.Num() > 0)
{
	Warning(f"Found {OrphanSources.Num()} orphaned media source assets with zero AssetRegistry referencers.");
}
else
{
	Log(f"All {InspectedFileSources + InspectedImgSources} media source assets have active package referencers.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
