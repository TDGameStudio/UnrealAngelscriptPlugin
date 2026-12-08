/**
 * @version v1
 * @summary Audits all project UDataTable assets for empty tables, oversized row budgets, and case-insensitive row key collisions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:DataTableAuthoring
 *
 * profile-data-table-empty-and-row-count-budgets
 */
/**
 * @begin profile-data-table-empty-and-row-count-budgets
 * @summary Scans /Game UDataTable assets using GetRowNames to flag empty tables, tables exceeding the row budget, and case-colliding row names.
 * @topic CodeMode
 */
const int32 MaxRowBudget = 2000;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray EmptyTables;
FJsonArray OversizedTables;
FJsonArray CaseCollisions;
int32 ScannedTables = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (!Asset.IsInstanceOf(UDataTable::StaticClass()))
	{
		continue;
	}

	UDataTable Table = Cast<UDataTable>(Asset.GetAsset());
	if (Table == nullptr)
	{
		continue;
	}

	ScannedTables += 1;
	TArray<FName> RowNames = Table.GetRowNames();

	if (RowNames.Num() == 0)
	{
		EmptyTables.AddString(Table.GetPathName());
		continue;
	}

	if (RowNames.Num() > MaxRowBudget)
	{
		FJsonObject BigEntry;
		BigEntry.SetStringField("tablePath", Table.GetPathName());
		BigEntry.SetNumberField("rowCount", RowNames.Num());
		OversizedTables.AddObject(BigEntry);
	}

	TMap<FString, FString> LowerToOriginal;
	for (int32 RIdx = 0; RIdx < RowNames.Num(); ++RIdx)
	{
		FString Original = RowNames[RIdx].ToString();
		FString Lower = Original.ToLower();
		FString FirstSeen;
		if (LowerToOriginal.Find(Lower, FirstSeen) && FirstSeen != Original)
		{
			FJsonObject Collision;
			Collision.SetStringField("tablePath", Table.GetPathName());
			Collision.SetStringField("firstRow", FirstSeen);
			Collision.SetStringField("collidingRow", Original);
			CaseCollisions.AddObject(Collision);
		}
		else
		{
			LowerToOriginal.Add(Lower, Original);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTables", ScannedTables);
Report.SetNumberField("maxRowBudget", MaxRowBudget);
Report.SetNumberField("emptyTableCount", EmptyTables.Num());
Report.SetNumberField("oversizedTableCount", OversizedTables.Num());
Report.SetNumberField("caseCollisionCount", CaseCollisions.Num());
Report.SetArrayField("emptyTables", EmptyTables);
Report.SetArrayField("oversizedTables", OversizedTables);
Report.SetArrayField("caseCollisions", CaseCollisions);

if (EmptyTables.Num() > 0 || OversizedTables.Num() > 0 || CaseCollisions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "DataTable budget audit found {} empty, {} oversized, and {} case-colliding rows across {} tables.", EmptyTables.Num(), OversizedTables.Num(), CaseCollisions.Num(), ScannedTables);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} DataTables passed emptiness, row-budget, and case-uniqueness checks.", ScannedTables);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
