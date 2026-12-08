/**
 * @version v1
 * @summary Audits parity between JSON-backed UDataTable assets and their external source JSON files to flag schema or row drift.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataTableAuthoring
 *
 * validate-data-table-json-reimport-parity
 */
/**
 * @begin validate-data-table-json-reimport-parity
 * @summary Compares GetTableAsJSON output against on-disk JSON import files for row key parity and unapplied reimport changes.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Mismatches;
int32 ScannedJsonTables = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("DataTable"))
	{
		continue;
	}

	UDataTable Table = Cast<UDataTable>(Asset.GetAsset());
	if (Table == nullptr || Table.AssetImportData == nullptr)
	{
		continue;
	}

	FString SourceFile = Table.AssetImportData.GetFirstFilename();
	if (SourceFile.IsEmpty() || !SourceFile.EndsWith(".json"))
	{
		continue;
	}

	ScannedJsonTables += 1;

	FString DiskJson;
	if (!FFileHelper::LoadFileToString(DiskJson, SourceFile))
	{
		FJsonObject Missing;
		Missing.SetStringField("tablePath", Table.GetPathName());
		Missing.SetStringField("sourceFile", SourceFile);
		Missing.SetStringField("status", "MissingSourceFile");
		Mismatches.AddObject(Missing);
		continue;
	}

	FString AssetJson = Table.GetTableAsJSON(EDataTableExportFlags::UseJsonObjectsForStructs);
	FString CompactDisk = DiskJson.Replace("\r\n", "\n").TrimStartAndEnd();
	FString CompactAsset = AssetJson.Replace("\r\n", "\n").TrimStartAndEnd();

	if (CompactDisk != CompactAsset)
	{
		FJsonObject Diff;
		Diff.SetStringField("tablePath", Table.GetPathName());
		Diff.SetStringField("sourceFile", SourceFile);
		Diff.SetStringField("status", "ContentDrifted");
		Diff.SetNumberField("assetRowCount", Table.GetRowNames().Num());
		Diff.SetNumberField("diskByteLength", CompactDisk.Len());
		Diff.SetNumberField("assetByteLength", CompactAsset.Len());
		Mismatches.AddObject(Diff);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedJsonTables", ScannedJsonTables);
Report.SetNumberField("mismatchCount", Mismatches.Num());
Report.SetArrayField("mismatches", Mismatches);

if (Mismatches.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} JSON DataTable reimport parity issues out of {} tables.", Mismatches.Num(), ScannedJsonTables);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} JSON-backed DataTables are in sync with their source files.", ScannedJsonTables);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
