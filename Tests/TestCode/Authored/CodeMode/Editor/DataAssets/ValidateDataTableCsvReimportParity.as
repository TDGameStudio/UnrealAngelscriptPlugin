/**
 * @version v1
 * @summary Audits parity between UDataTable asset contents and their source CSV import files to catch unsynced editor edits.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataTableAuthoring
 *
 * validate-data-table-csv-reimport-parity
 */
/**
 * @begin validate-data-table-csv-reimport-parity
 * @summary Exports each CSV-backed UDataTable via GetTableAsCSV and compares normalized row counts and content hashes against disk CSV sources.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray DriftedTables;
FJsonArray MissingSources;
int32 ScannedCsvTables = 0;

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
	if (SourceFile.IsEmpty() || !SourceFile.EndsWith(".csv"))
	{
		continue;
	}

	ScannedCsvTables += 1;

	FString DiskCsv;
	if (!FFileHelper::LoadFileToString(DiskCsv, SourceFile))
	{
		FJsonObject Missing;
		Missing.SetStringField("tablePath", Table.GetPathName());
		Missing.SetStringField("missingSourceFile", SourceFile);
		MissingSources.AddObject(Missing);
		continue;
	}

	FString AssetCsv = Table.GetTableAsCSV(EDataTableExportFlags::None);
	FString NormalizedDisk = DiskCsv.Replace("\r\n", "\n").TrimStartAndEnd();
	FString NormalizedAsset = AssetCsv.Replace("\r\n", "\n").TrimStartAndEnd();

	if (NormalizedDisk != NormalizedAsset)
	{
		TArray<FString> DiskLines;
		TArray<FString> AssetLines;
		NormalizedDisk.ParseIntoArrayLines(DiskLines, true);
		NormalizedAsset.ParseIntoArrayLines(AssetLines, true);

		FJsonObject Drift;
		Drift.SetStringField("tablePath", Table.GetPathName());
		Drift.SetStringField("sourceFile", SourceFile);
		Drift.SetNumberField("diskLineCount", DiskLines.Num());
		Drift.SetNumberField("assetLineCount", AssetLines.Num());
		Drift.SetNumberField("lineDelta", AssetLines.Num() - DiskLines.Num());
		DriftedTables.AddObject(Drift);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCsvTables", ScannedCsvTables);
Report.SetNumberField("driftedCount", DriftedTables.Num());
Report.SetNumberField("missingSourceCount", MissingSources.Num());
Report.SetArrayField("driftedTables", DriftedTables);
Report.SetArrayField("missingSources", MissingSources);

if (DriftedTables.Num() > 0 || MissingSources.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "CSV parity audit found {} drifted tables and {} missing source files across {} CSV-backed DataTables.", DriftedTables.Num(), MissingSources.Num(), ScannedCsvTables);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} CSV-backed DataTables match their on-disk source files.", ScannedCsvTables);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
