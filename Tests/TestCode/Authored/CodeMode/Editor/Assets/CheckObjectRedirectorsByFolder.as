/**
 * @version v1
 * @summary Inventory all UObjectRedirector assets under /Game, group counts by top-level folder, and flag redirectors still holding referencers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-object-redirectors-by-folder
 */
/**
 * @begin check-object-redirectors-by-folder
 * @summary Query UObjectRedirector assets via GetAssetsByClass and report per-module counts and active referencer totals.
 * @topic CodeMode
 */
TArray<FAssetData> RedirectorAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath("/Script/CoreUObject.ObjectRedirector"), RedirectorAssets, false);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

TMap<FString, int32> FolderCounts;
FJsonArray ActiveRedirectors;
int32 TotalGameRedirectors = 0;

for (int32 Index = 0; Index < RedirectorAssets.Num(); ++Index)
{
	FAssetData Asset = RedirectorAssets[Index];
	FString PkgPath = FString::Format("{}", Asset.PackagePath);
	if (!PkgPath.StartsWith("/Game/"))
	{
		continue;
	}

	TotalGameRedirectors += 1;
	TArray<FString> Segments;
	PkgPath.ParseIntoArray(Segments, "/", true);
	FString TopFolder = Segments.Num() >= 2 ? FString::Format("/Game/{}", Segments[1]) : "/Game";

	int32 ExistingCount = 0;
	FolderCounts.Find(TopFolder, ExistingCount);
	FolderCounts.Add(TopFolder, ExistingCount + 1);

	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Asset.PackageName, RefOptions, Referencers);
	if (Referencers.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("redirector", Asset.GetObjectPathString());
		Entry.SetNumberField("referencerCount", Referencers.Num());
		ActiveRedirectors.AddObject(Entry);
	}
}

FJsonObject FolderSummary;
TArray<FString> FolderCounts_Keys;
FolderCounts.GetKeys(FolderCounts_Keys);
for (int32 FolderCounts_Idx = 0; FolderCounts_Idx < FolderCounts_Keys.Num(); ++FolderCounts_Idx)
{
	FString MapKey = FolderCounts_Keys[FolderCounts_Idx];
	int32 MapValue = 0;
	FolderCounts.Find(MapKey, MapValue);
	FolderSummary.SetNumberField(MapKey, MapValue);
}

FJsonObject Report;
Report.SetNumberField("totalGameRedirectors", TotalGameRedirectors);
Report.SetNumberField("activeReferencedRedirectors", ActiveRedirectors.Num());
Report.SetObjectField("countsByTopFolder", FolderSummary);
Report.SetArrayField("activeRedirectors", ActiveRedirectors);

if (TotalGameRedirectors > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} ObjectRedirector assets under /Game ({} still referenced).", TotalGameRedirectors, ActiveRedirectors.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Redirector inventory complete across {} top-level folders.", FolderCounts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
