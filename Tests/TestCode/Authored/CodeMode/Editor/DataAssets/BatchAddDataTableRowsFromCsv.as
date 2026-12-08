/**
 * @version v1
 * @summary Batch-inserts missing rows from a staging CSV file into a target UDataTable using FDataTableEditorUtils inside a scoped transaction.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataTableAuthoring
 *
 * batch-add-data-table-rows-from-csv
 */
/**
 * @begin batch-add-data-table-rows-from-csv
 * @summary Parses a staging CSV file and appends new rows to a UDataTable via FDataTableEditorUtils::AddRow with change notifications.
 * @topic CodeMode
 */
const FString TargetTablePath = "/Game/Data/Items/DT_WeaponBalance.DT_WeaponBalance";
const FString StagingCsvPath = FPaths::ProjectContentDir() + "Data/Staging/WeaponBalanceAdditions.csv";

UDataTable TargetTable = Cast<UDataTable>(UEditorAssetSubsystem::Get().LoadAsset(TargetTablePath));
if (TargetTable == nullptr)
{
	Throw(FString::Format("Unable to load target DataTable: {}", TargetTablePath));
}

FString CsvContent;
if (!FFileHelper::LoadFileToString(CsvContent, StagingCsvPath))
{
	Throw(FString::Format("Unable to read staging CSV file: {}", StagingCsvPath));
}

TArray<FString> Lines;
CsvContent.ParseIntoArrayLines(Lines, true);
if (Lines.Num() < 2)
{
	Throw("Staging CSV must contain a header row and at least one data row.");
}

TSet<FName> ExistingRowSet;
TArray<FName> ExistingNames = TargetTable.GetRowNames();
for (int32 Idx = 0; Idx < ExistingNames.Num(); ++Idx)
{
	ExistingRowSet.Add(ExistingNames[Idx]);
}

FJsonArray InsertedRows;
FJsonArray SkippedRows;
int32 MalformedLines = 0;

FScopedTransaction Transaction(FText::FromString("Batch Add DataTable Rows From CSV"));
FDataTableEditorUtils::BroadcastPreChange(TargetTable, EDataTableChangeInfo::RowList);
TargetTable.Modify();

for (int32 LineIdx = 1; LineIdx < Lines.Num(); ++LineIdx)
{
	FString RawLine = Lines[LineIdx].TrimStartAndEnd();
	if (RawLine.IsEmpty())
	{
		continue;
	}

	TArray<FString> Columns;
	RawLine.ParseIntoArray(Columns, ",", false);
	if (Columns.Num() < 2 || Columns[0].IsEmpty())
	{
		MalformedLines += 1;
		continue;
	}

	FName RowName = FName(Columns[0].TrimStartAndEnd());
	if (ExistingRowSet.Contains(RowName))
	{
		SkippedRows.AddString(RowName.ToString());
		continue;
	}

	if (FDataTableEditorUtils::AddRow(TargetTable, RowName))
	{
		FDataTableEditorUtils::ImportRowFromCsvLine(TargetTable, RowName, Lines[0], RawLine);
		ExistingRowSet.Add(RowName);
		InsertedRows.AddString(RowName.ToString());
	}
}

FDataTableEditorUtils::BroadcastPostChange(TargetTable, EDataTableChangeInfo::RowList);
TargetTable.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("tablePath", TargetTablePath);
Report.SetStringField("stagingCsvPath", StagingCsvPath);
Report.SetNumberField("insertedCount", InsertedRows.Num());
Report.SetNumberField("skippedExistingCount", SkippedRows.Num());
Report.SetNumberField("malformedLineCount", MalformedLines);
Report.SetArrayField("insertedRows", InsertedRows);
Report.SetArrayField("skippedRows", SkippedRows);

UE_LOGFMT(LogAngelscript, Log, "Inserted {} new rows into {} ({} already existed, {} malformed).", InsertedRows.Num(), TargetTable.GetName(), SkippedRows.Num(), MalformedLines);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
