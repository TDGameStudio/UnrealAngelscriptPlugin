/**
 * @version v1
 * @summary Audits numeric columns across UDataTable rows for NaN, infinity, negative balance costs, and extreme statistical outliers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataTables
 * @topic Cap:FPropertyBridge
 *
 * check-data-table-numeric-balance-ranges-and-na-n
 */
/**
 * @begin check-data-table-numeric-balance-ranges-and-na-n
 * @summary Walks numeric FProperty cells in UDataTable::GetRowMap() to flag non-finite floats, negative cost/health/damage values, and extreme outliers.
 * @topic CodeMode
 */
TArray<FAssetData> TableAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("DataTable")), TableAssets);

FJsonArray NonFiniteFindings;
FJsonArray NegativeBalanceFindings;
FJsonArray ExtremeOutliers;
int32 ScannedNumericCells = 0;
int32 ScannedTables = 0;
float64 ExtremeMagnitudeLimit = 1000000.0;

for (int32 i = 0; i < TableAssets.Num(); ++i)
{
	UDataTable Table = Cast<UDataTable>(TableAssets[i].GetAsset());
	if (Table == nullptr || Table.GetRowStruct() == nullptr)
	{
		continue;
	}

	ScannedTables++;
	FString TablePath = Table.GetPathName();
	UScriptStruct RowStruct = Table.GetRowStruct();
	TMap<FName, FDataTableRowView> RowMap = Table.GetRowMap();

	for (auto& __Pair : RowMap)
	{
		auto RowName = __Pair.Key;
		auto RowView = __Pair.Value;
		if (!RowView.IsValid())
		{
			continue;
		}

		TArray<FString> NumericFields;
		TArray<float64> NumericValues;
		Reflection::ExtractNumericFieldsFromStruct(RowStruct, RowView, NumericFields, NumericValues);

		for (int32 n = 0; n < NumericFields.Num(); ++n)
		{
			ScannedNumericCells++;
			FString Field = NumericFields[n];
			float64 Val = NumericValues[n];

			if (!FMath::IsFinite(Val))
			{
				FJsonObject BadNum;
				BadNum.SetStringField("table", TablePath);
				BadNum.SetStringField("rowName", RowName.ToString());
				BadNum.SetStringField("field", Field);
				NonFiniteFindings.AddObject(BadNum);
				continue;
			}

			FString LowerField = Field.ToLower();
			bool bMustBeNonNegative = LowerField.Contains("health") || LowerField.Contains("cost") || LowerField.Contains("price") || LowerField.Contains("cooldown") || LowerField.Contains("weight");
			if (bMustBeNonNegative && Val < 0.0)
			{
				FJsonObject NegItem;
				NegItem.SetStringField("table", TablePath);
				NegItem.SetStringField("rowName", RowName.ToString());
				NegItem.SetStringField("field", Field);
				NegItem.SetNumberField("value", Val);
				NegativeBalanceFindings.AddObject(NegItem);
			}

			if (FMath::Abs(Val) > ExtremeMagnitudeLimit)
			{
				FJsonObject Outlier;
				Outlier.SetStringField("table", TablePath);
				Outlier.SetStringField("rowName", RowName.ToString());
				Outlier.SetStringField("field", Field);
				Outlier.SetNumberField("value", Val);
				ExtremeOutliers.AddObject(Outlier);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTables", ScannedTables);
Report.SetNumberField("scannedNumericCells", ScannedNumericCells);
Report.SetNumberField("nonFiniteCount", NonFiniteFindings.Num());
Report.SetNumberField("negativeBalanceCount", NegativeBalanceFindings.Num());
Report.SetNumberField("extremeOutlierCount", ExtremeOutliers.Num());
Report.SetArrayField("nonFiniteFindings", NonFiniteFindings);
Report.SetArrayField("negativeBalanceFindings", NegativeBalanceFindings);
Report.SetArrayField("extremeOutliers", ExtremeOutliers);

UE_LOGFMT(LogAngelscript, Log, "DataTable numeric balance audit: {} cells in {} tables; {} NaN/Inf, {} negative balance, {} extreme outliers.", ScannedNumericCells, ScannedTables, NonFiniteFindings.Num(), NegativeBalanceFindings.Num(), ExtremeOutliers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
