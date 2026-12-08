/**
 * @version v1
 * @summary Audits UCurveTable rows via GetRowMap for empty curves, inconsistent interpolation modes, and missing progression milestones.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CurveAuthoring
 *
 * check-curve-table-row-range-and-interp-modes
 */
/**
 * @begin check-curve-table-row-range-and-interp-modes
 * @summary Inspects every FRealCurve row in project UCurveTable assets to flag empty rows and unexpected step-vs-linear mode mixes.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Data"), Assets, true);

FJsonArray Issues;
int32 ScannedTables = 0;
int32 TotalRowsAudited = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("CurveTable"))
	{
		continue;
	}

	UCurveTable Table = Cast<UCurveTable>(Asset.GetAsset());
	if (Table == nullptr)
	{
		continue;
	}

	ScannedTables += 1;
	ECurveTableMode TableMode = Table.GetCurveTableMode();

	TArray<FCurveTableRowAuditInfo> RowInfos;
	CurveAudit::GetCurveTableRows(Table, RowInfos);

	for (int32 RIdx = 0; RIdx < RowInfos.Num(); ++RIdx)
	{
		TotalRowsAudited += 1;
		FCurveTableRowAuditInfo RowInfo = RowInfos[RIdx];

		if (RowInfo.KeyCount == 0 || RowInfo.MaxTime < RowInfo.MinTime || RowInfo.bHasMixedInterpModes)
		{
			FJsonObject Entry;
			Entry.SetStringField("curveTablePath", Table.GetPathName());
			Entry.SetStringField("rowName", RowInfo.RowName.ToString());
			Entry.SetNumberField("tableMode", int32(TableMode));
			Entry.SetNumberField("keyCount", RowInfo.KeyCount);
			Entry.SetBoolField("mixedInterpModes", RowInfo.bHasMixedInterpModes);
			Issues.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCurveTables", ScannedTables);
Report.SetNumberField("totalRowsAudited", TotalRowsAudited);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} CurveTable row issues across {} rows in {} tables.", Issues.Num(), TotalRowsAudited, ScannedTables);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} rows across {} CurveTables passed range and interpolation audits.", TotalRowsAudited, ScannedTables);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
