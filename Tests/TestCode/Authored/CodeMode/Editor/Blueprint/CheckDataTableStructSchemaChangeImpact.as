/**
 * @version v1
 * @summary Audits DataTables bound to a UserDefinedStruct before schema edits and exports pre-migration JSON backups of affected rows.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:AssetRegistry
 *
 * check-data-table-struct-schema-change-impact
 */
/**
 * @begin check-data-table-struct-schema-change-impact
 * @summary Locates all DataTables referencing a target UserDefinedStruct, counts populated rows on deprecated columns, and writes pre-migration backups.
 * @topic CodeMode
 */
FName TargetStructPkg = FName("/Game/Data/Structs/S_QuestObjectiveRow");
FString DeprecatedColumn = "LegacyRewardGold";
FString BackupDir = FPaths::ProjectSavedDir() + "MigrationBackups/QuestObjectiveRow/";

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = false;

TArray<FName> ReferencerPkgs;
IAssetRegistry::GetReferencers(TargetStructPkg, RefOptions, ReferencerPkgs);

int32 TablesMatched = 0;
int32 TotalRowsImpacted = 0;
int32 NonZeroDeprecatedValues = 0;
FJsonArray TableSummaries;

for (int32 RIdx = 0; RIdx < ReferencerPkgs.Num(); ++RIdx)
{
	TArray<FAssetData> PkgAssets;
	IAssetRegistry::GetAssetsByPackageName(ReferencerPkgs[RIdx], PkgAssets);
	for (int32 AIdx = 0; AIdx < PkgAssets.Num(); ++AIdx)
	{
		if (PkgAssets[AIdx].AssetClassPath.AssetName != FName("DataTable"))
		{
			continue;
		}

		UDataTable Table = Cast<UDataTable>(PkgAssets[AIdx].GetAsset());
		if (Table == nullptr)
		{
			continue;
		}

		TablesMatched += 1;
		TArray<FName> RowNames;
		Table.GetRowNames(RowNames);
		TotalRowsImpacted += RowNames.Num();

		FString BackupJson = Table.GetTableAsJSON();
		FString BackupFile = BackupDir + PkgAssets[AIdx].AssetName.ToString() + ".json";
		FFileHelper::SaveStringToFile(BackupJson, BackupFile);

		int32 PopulatedInTable = 0;
		for (int32 RowIdx = 0; RowIdx < RowNames.Num(); ++RowIdx)
		{
			FString FieldVal;
			if (Reflection::GetDataTableRowFieldText(Table, RowNames[RowIdx], DeprecatedColumn, FieldVal))
			{
				if (!FieldVal.IsEmpty() && FieldVal != "0" && FieldVal != "None")
				{
					PopulatedInTable += 1;
					NonZeroDeprecatedValues += 1;
				}
			}
		}

		FJsonObject Item;
		Item.SetStringField("dataTable", PkgAssets[AIdx].PackageName.ToString());
		Item.SetNumberField("rowCount", RowNames.Num());
		Item.SetNumberField("nonDefaultDeprecatedFieldRows", PopulatedInTable);
		Item.SetStringField("backupPath", BackupFile);
		TableSummaries.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("targetStruct", TargetStructPkg.ToString());
Report.SetStringField("deprecatedColumn", DeprecatedColumn);
Report.SetNumberField("tablesMatched", TablesMatched);
Report.SetNumberField("totalRowsImpacted", TotalRowsImpacted);
Report.SetNumberField("nonZeroDeprecatedValues", NonZeroDeprecatedValues);
Report.SetArrayField("tableSummaries", TableSummaries);

UE_LOGFMT(LogAngelscript, Log, "Audited {} DataTables ({} total rows) for {}; {} rows hold non-default values in {}.", TablesMatched, TotalRowsImpacted, TargetStructPkg, NonZeroDeprecatedValues, DeprecatedColumn);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
