/**
 * @version v1
 * @summary Scans /Game UDataTable assets for FText fields that are CultureInvariant or unbacked by StringTables and therefore bypass localization.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-hardcoded-non-localized-ui-text-in-data-ta
 */
/**
 * @begin check-hardcoded-non-localized-ui-text-in-data-ta
 * @summary Inspects FText columns in /Game DataTables via TextInspector to catch culture-invariant strings and missing localization keys.
 * @topic CodeMode
 */
TArray<FAssetData> DataTables;
FTopLevelAssetPath DtClass(FName("/Script/Engine"), FName("DataTable"));
IAssetRegistry::GetAssetsByClass(DtClass, DataTables);

FJsonArray OffendingRows;
int32 TablesAudited = 0;
int32 TotalTextCells = 0;

for (int32 i = 0; i < DataTables.Num() && TablesAudited < 200; ++i)
{
	FString Pkg = DataTables[i].PackageName.ToString();
	if (!Pkg.StartsWith("/Game/"))
	{
		continue;
	}

	TablesAudited += 1;
	TArray<FDataTableTextAuditEntry> TextEntries;
	TextInspector::AuditDataTableTexts(DataTables[i].GetSoftObjectPath().ToString(), TextEntries);
	TotalTextCells += TextEntries.Num();

	for (int32 t = 0; t < TextEntries.Num(); ++t)
	{
		FDataTableTextAuditEntry Cell = TextEntries[t];
		if (Cell.bIsCultureInvariant || Cell.Namespace.IsEmpty() || Cell.Key.IsEmpty())
		{
			FJsonObject Issue;
			Issue.SetStringField("dataTable", Pkg);
			Issue.SetStringField("rowName", Cell.RowName);
			Issue.SetStringField("columnName", Cell.ColumnName);
			Issue.SetBoolField("isCultureInvariant", Cell.bIsCultureInvariant);
			Issue.SetStringField("sourcePreview", Cell.SourceString.Left(64));
			OffendingRows.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetBoolField("passed", OffendingRows.Num() == 0);
Report.SetNumberField("tablesAudited", TablesAudited);
Report.SetNumberField("totalTextCells", TotalTextCells);
Report.SetNumberField("nonLocalizedCellCount", OffendingRows.Num());
Report.SetArrayField("offendingRows", OffendingRows);

UE_LOGFMT(LogAngelscript, Log, "Audited {} DataTables ({} FText cells): {} hardcoded or culture-invariant entries.", TablesAudited, TotalTextCells, OffendingRows.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
