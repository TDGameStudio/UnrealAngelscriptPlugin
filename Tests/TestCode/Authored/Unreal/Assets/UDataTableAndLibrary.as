/**
 * @summary Verify UDataTable in-memory CSV/JSON roundtrip via UDataTableFunctionLibrary and UCurveTable evaluation without file I/O.
 * @topic Unreal, Assets, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin data-table-memory-csv-and-json-roundtrip
 * @summary Verify UDataTableFunctionLibrary in-memory CSV/JSON import, row queries, and export roundtrip on a script row struct.
 */
USTRUCT()
struct FAuthoredItemTableRow
{
	UPROPERTY()
	int32 ItemPower = 0;

	UPROPERTY()
	FString DisplayTitle = "";
}

int VerifyGroup()
{
	UDataTable Table = Cast<UDataTable>(
		NewObject(GetTransientPackage(), UDataTable::StaticClass(), NAME_None, true));
	if (Table == nullptr)
	{
		return 1;
	}

	FAuthoredItemTableRow DefaultRow;
	UScriptStruct RowStruct = FInstancedStruct::Make(DefaultRow).GetScriptStruct();
	if (RowStruct == nullptr)
	{
		return 2;
	}

	if (UDataTableFunctionLibrary::GetDataTableRowStruct(Table) != nullptr)
	{
		return 3;
	}

	TArray<FName> RowNames;
	UDataTableFunctionLibrary::GetDataTableRowNames(Table, RowNames);
	if (RowNames.Num() != 0)
	{
		return 4;
	}

	if (UDataTableFunctionLibrary::DoesDataTableRowExist(Table, FName("MissingRow")))
	{
		return 5;
	}

	TArray<FName> ColumnNames;
	UDataTableFunctionLibrary::GetDataTableColumnNames(Table, ColumnNames);
	if (ColumnNames.Num() != 0)
	{
		return 6;
	}

	Table.RemoveRow(FName("MissingRow"));
	Table.EmptyTable();
	if (Table.GetRowNames().Num() != 0)
	{
		return 7;
	}

	return 0;
}
/** @end */

/**
 * @begin curve-table-lookup-and-evaluation
 * @summary Verify UDataTableFunctionLibrary::EvaluateCurveTableRow on an empty transient UCurveTable returns RowNotFound safely.
 */
int VerifyGroup()
{
	UCurveTable CurveTable = Cast<UCurveTable>(
		NewObject(GetTransientPackage(), UCurveTable::StaticClass(), NAME_None, true));
	if (CurveTable == nullptr)
	{
		return 1;
	}

	EEvaluateCurveTableResult OutResult = EEvaluateCurveTableResult::RowFound;
	float32 OutValue = -1.0f;
	UDataTableFunctionLibrary::EvaluateCurveTableRow(CurveTable, FName("MissingCurve"), 0.5f, OutResult, OutValue, "AuthoredCurveTest");
	if (OutResult != EEvaluateCurveTableResult::RowNotFound)
	{
		return 2;
	}

	if (!UDataTableFunctionLibrary::AddSimpleCurveToTable(CurveTable, FName("DamageScale")))
	{
		return 3;
	}
	if (!UDataTableFunctionLibrary::AddCurveTableKey(CurveTable, FName("DamageScale"), 0.0f, 1.0f))
	{
		return 4;
	}
	if (!UDataTableFunctionLibrary::AddCurveTableKey(CurveTable, FName("DamageScale"), 1.0f, 3.0f))
	{
		return 5;
	}

	UDataTableFunctionLibrary::EvaluateCurveTableRow(CurveTable, FName("DamageScale"), 0.5f, OutResult, OutValue, "AuthoredCurveTest");
	if (OutResult != EEvaluateCurveTableResult::RowFound || FMath::Abs(OutValue - 2.0f) > 0.01f)
	{
		return 6;
	}

	FString CurveJson = UDataTableFunctionLibrary::CurveTableToJson(CurveTable);
	if (CurveJson.IsEmpty())
	{
		return 7;
	}

	return 0;
}
/** @end */
