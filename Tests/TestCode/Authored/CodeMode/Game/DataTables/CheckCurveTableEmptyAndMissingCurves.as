/**
 * @version v1
 * @summary Audits UCurveTable assets to flag empty tables, curves with zero keys, and single-key constant curves.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CurveTables
 *
 * check-curve-table-empty-and-missing-curves
 */
/**
 * @begin check-curve-table-empty-and-missing-curves
 * @summary Iterates UCurveTable::GetRowMap() across project CurveTables to detect empty tables, zero-key curves, and flat constant curves.
 * @topic CodeMode
 */
TArray<FAssetData> CurveAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("CurveTable")), CurveAssets);

FJsonArray EmptyTables;
FJsonArray ZeroKeyCurves;
FJsonArray SingleKeyCurves;
int32 ScannedTables = 0;
int32 TotalCurves = 0;

for (int32 i = 0; i < CurveAssets.Num(); ++i)
{
	UCurveTable Table = Cast<UCurveTable>(CurveAssets[i].GetAsset());
	if (Table == nullptr)
	{
		continue;
	}

	ScannedTables++;
	FString TablePath = Table.GetPathName();
	TMap<FName, FRealCurve> RowMap = Table.GetRowMap();

	if (RowMap.Num() == 0)
	{
		FJsonObject EmptyItem;
		EmptyItem.SetStringField("curveTable", TablePath);
		EmptyTables.AddObject(EmptyItem);
		continue;
	}

	for (auto& __Pair : RowMap)
	{
		auto RowName = __Pair.Key;
		auto CurvePtr = __Pair.Value;
		TotalCurves++;
		if (CurvePtr == nullptr || CurvePtr.GetNumKeys() == 0)
		{
			FJsonObject ZeroItem;
			ZeroItem.SetStringField("curveTable", TablePath);
			ZeroItem.SetStringField("rowName", RowName.ToString());
			ZeroKeyCurves.AddObject(ZeroItem);
		}
		else if (CurvePtr.GetNumKeys() == 1)
		{
			FJsonObject SingleItem;
			SingleItem.SetStringField("curveTable", TablePath);
			SingleItem.SetStringField("rowName", RowName.ToString());
			SingleItem.SetNumberField("constantValue", CurvePtr.Eval(0.0f));
			SingleKeyCurves.AddObject(SingleItem);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCurveTables", ScannedTables);
Report.SetNumberField("totalCurves", TotalCurves);
Report.SetNumberField("emptyTableCount", EmptyTables.Num());
Report.SetNumberField("zeroKeyCurveCount", ZeroKeyCurves.Num());
Report.SetNumberField("singleKeyCurveCount", SingleKeyCurves.Num());
Report.SetArrayField("emptyTables", EmptyTables);
Report.SetArrayField("zeroKeyCurves", ZeroKeyCurves);
Report.SetArrayField("singleKeyCurves", SingleKeyCurves);

UE_LOGFMT(LogAngelscript, Log, "CurveTable key census: {} tables ({} curves); {} empty tables, {} zero-key curves, {} single-key curves.", ScannedTables, TotalCurves, EmptyTables.Num(), ZeroKeyCurves.Num(), SingleKeyCurves.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
