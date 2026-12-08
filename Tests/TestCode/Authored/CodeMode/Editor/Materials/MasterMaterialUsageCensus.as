/**
 * @version v1
 * @summary Builds a project-wide census mapping each master material to its direct referencer count and flags orphaned or single-use masters.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * master-material-usage-census
 */
/**
 * @begin master-material-usage-census
 * @summary Enumerates UMaterial assets under /Game, counts AssetRegistry referencers for each master, and reports orphaned or low-reuse masters.
 * @topic CodeMode
 */
TArray<FAssetData> AllMaterials;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), AllMaterials);

FJsonArray CensusEntries;
int32 TotalMasters = 0;
int32 OrphanedMasters = 0;
int32 SingleUseMasters = 0;

for (int32 Index = 0; Index < AllMaterials.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", AllMaterials[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	TotalMasters += 1;
	FAssetRegistryDependencyOptions DepOptions;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(AllMaterials[Index].PackageName, DepOptions, Referencers);
	int32 RefCount = Referencers.Num();

	if (RefCount == 0)
	{
		OrphanedMasters += 1;
	}
	else if (RefCount == 1)
	{
		SingleUseMasters += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("packageName", PackageStr);
	Entry.SetNumberField("referencerCount", RefCount);
	Entry.SetBoolField("isOrphaned", RefCount == 0);
	Entry.SetBoolField("isSingleUse", RefCount == 1);
	CensusEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalMasters", TotalMasters);
Report.SetNumberField("orphanedMasters", OrphanedMasters);
Report.SetNumberField("singleUseMasters", SingleUseMasters);
Report.SetArrayField("masters", CensusEntries);

UE_LOGFMT(LogAngelscript, Log, "Master material census completed: {} total, {} orphaned, {} single-use.", TotalMasters, OrphanedMasters, SingleUseMasters);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
