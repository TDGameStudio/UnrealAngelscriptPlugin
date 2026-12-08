/**
 * @version v1
 * @summary Audits UDataTable hard package dependencies via AssetRegistry to catch tables pulling heavy art or blueprint chains into memory.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:DataTables
 * @topic Cap:AssetRegistry
 *
 * check-data-table-hard-reference-pull-in-chain
 */
/**
 * @begin check-data-table-hard-reference-pull-in-chain
 * @summary Queries hard package dependencies of every UDataTable asset and flags tables with excessive hard-referenced art or actor packages.
 * @topic CodeMode
 */
TArray<FAssetData> TableAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("DataTable")), TableAssets);

FAssetRegistryDependencyOptions HardOnlyOptions;
HardOnlyOptions.bIncludeSoftPackageReferences = false;
HardOnlyOptions.bIncludeHardPackageReferences = true;
HardOnlyOptions.bIncludeSearchableNames = false;
HardOnlyOptions.bIncludeSoftManagementReferences = false;
HardOnlyOptions.bIncludeHardManagementReferences = false;

FJsonArray HeavyHardRefTables;
int32 HardDepThreshold = 10;
int32 TotalHardDeps = 0;

for (int32 i = 0; i < TableAssets.Num(); ++i)
{
	FName PackageName = TableAssets[i].PackageName;
	TArray<FName> HardDeps;
	IAssetRegistry::GetDependencies(PackageName, HardOnlyOptions, HardDeps);

	int32 ContentHardDeps = 0;
	FJsonArray SampleDeps;
	for (int32 d = 0; d < HardDeps.Num(); ++d)
	{
		FString DepPath = HardDeps[d].ToString();
		if (DepPath.StartsWith("/Game/"))
		{
			ContentHardDeps++;
			if (SampleDeps.Num() < 8)
			{
				SampleDeps.AddString(DepPath);
			}
		}
	}

	TotalHardDeps += ContentHardDeps;
	if (ContentHardDeps >= HardDepThreshold)
	{
		FJsonObject Item;
		Item.SetStringField("tablePackage", PackageName.ToString());
		Item.SetNumberField("contentHardDepCount", ContentHardDeps);
		Item.SetArrayField("sampleHardDeps", SampleDeps);
		HeavyHardRefTables.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTables", TableAssets.Num());
Report.SetNumberField("totalContentHardDeps", TotalHardDeps);
Report.SetNumberField("hardDepThreshold", HardDepThreshold);
Report.SetNumberField("heavyTableCount", HeavyHardRefTables.Num());
Report.SetArrayField("heavyHardRefTables", HeavyHardRefTables);

UE_LOGFMT(LogAngelscript, Log, "DataTable hard-reference audit: {} tables ({} /Game/ hard deps); {} tables exceed {} hard deps.", TableAssets.Num(), TotalHardDeps, HeavyHardRefTables.Num(), HardDepThreshold);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
