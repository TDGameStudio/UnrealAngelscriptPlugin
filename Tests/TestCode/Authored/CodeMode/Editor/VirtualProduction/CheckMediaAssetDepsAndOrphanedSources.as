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
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/MediaAssets"), FName("FileMediaSource")), FileMediaAssets);

TArray<FAssetData> ImgMediaAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/ImgMedia"), FName("ImgMediaSource")), ImgMediaAssets);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

FJsonArray OrphanSources;
int32 InspectedFileSources = 0;
int32 InspectedImgSources = 0;

for (int32 Index = 0; Index < FileMediaAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", FileMediaAssets[Index].PackageName);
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
	FString PackageStr = FString::Format("{}", ImgMediaAssets[Index].PackageName);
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
	UE_LOGFMT(LogAngelscript, Warning, "Found {} orphaned media source assets with zero AssetRegistry referencers.", OrphanSources.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} media source assets have active package referencers.", InspectedFileSources + InspectedImgSources);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
