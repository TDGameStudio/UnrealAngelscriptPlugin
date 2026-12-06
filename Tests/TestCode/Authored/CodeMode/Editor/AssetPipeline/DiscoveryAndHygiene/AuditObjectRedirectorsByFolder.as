/**
 * @version v1
 * @summary Inventory all UObjectRedirector assets under /Game, group counts by top-level folder, and flag redirectors still holding referencers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AssetRegistry
 *
 * audit-object-redirectors-by-folder
 */
/**
 * @begin audit-object-redirectors-by-folder
 * @summary Query UObjectRedirector assets via GetAssetsByClass and report per-module counts and active referencer totals.
 * @topic CodeMode
 */
TArray<FAssetData> RedirectorAssets;
AssetRegistry::GetAssetsByClass(FTopLevelAssetPath("/Script/CoreUObject.ObjectRedirector"), RedirectorAssets, false);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

TMap<FString, int32> FolderCounts;
FJsonArray ActiveRedirectors;
int32 TotalGameRedirectors = 0;

for (int32 Index = 0; Index < RedirectorAssets.Num(); ++Index)
{
	FAssetData Asset = RedirectorAssets[Index];
	FString PkgPath = f"{Asset.PackagePath}";
	if (!PkgPath.StartsWith("/Game/"))
	{
		continue;
	}

	TotalGameRedirectors += 1;
	TArray<FString> Segments;
	PkgPath.ParseIntoArray(Segments, "/", true);
	FString TopFolder = Segments.Num() >= 2 ? f"/Game/{Segments[1]}" : "/Game";

	int32 ExistingCount = 0;
	FolderCounts.Find(TopFolder, ExistingCount);
	FolderCounts.Add(TopFolder, ExistingCount + 1);

	TArray<FName> Referencers;
	AssetRegistry::GetReferencers(Asset.PackageName, RefOptions, Referencers);
	if (Referencers.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("redirector", Asset.GetObjectPathString());
		Entry.SetNumberField("referencerCount", Referencers.Num());
		ActiveRedirectors.AddObject(Entry);
	}
}

FJsonObject FolderSummary;
for (auto MapKey, auto MapValue : FolderCounts)
{
	FolderSummary.SetNumberField(MapKey, MapValue);
}

FJsonObject Report;
Report.SetNumberField("totalGameRedirectors", TotalGameRedirectors);
Report.SetNumberField("activeReferencedRedirectors", ActiveRedirectors.Num());
Report.SetObjectField("countsByTopFolder", FolderSummary);
Report.SetArrayField("activeRedirectors", ActiveRedirectors);

if (TotalGameRedirectors > 0)
{
	Warning(f"Found {TotalGameRedirectors} ObjectRedirector assets under /Game ({ActiveRedirectors.Num()} still referenced).");
}
Log(f"Redirector inventory complete across {FolderCounts.Num()} top-level folders.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
