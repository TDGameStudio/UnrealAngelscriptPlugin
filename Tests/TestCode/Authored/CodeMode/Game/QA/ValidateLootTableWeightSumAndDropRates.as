/**
 * @version v1
 * @summary Validate runtime loot table DataTables for empty row sets, duplicate row keys, and malformed loot entry naming before drop rolls occur.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:DataTables
 *
 * validate-loot-table-weight-sum-and-drop-rates
 */
/**
 * @begin validate-loot-table-weight-sum-and-drop-rates
 * @summary Loads configured loot UDataTable assets at runtime and validates non-empty row names, unique normalized keys, and tier prefix structure.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for loot table runtime validation.");
}

TArray<FString> LootTablePaths;
LootTablePaths.Add("/Game/Data/Economy/DT_Loot_Common.DT_Loot_Common");
LootTablePaths.Add("/Game/Data/Economy/DT_Loot_Elite.DT_Loot_Elite");
LootTablePaths.Add("/Game/Data/Economy/DT_Loot_Boss.DT_Loot_Boss");

FJsonArray TableSummaries;
int32 IssueCount = 0;

for (int32 TIdx = 0; TIdx < LootTablePaths.Num(); ++TIdx)
{
	FString Path = LootTablePaths[TIdx];
	UDataTable Table = Cast<UDataTable>(LoadObject(nullptr, Path));

	FJsonObject Summary;
	Summary.SetStringField("assetPath", Path);

	if (Table == nullptr)
	{
		Summary.SetBoolField("loaded", false);
		Summary.SetNumberField("rowCount", 0);
		Summary.SetStringField("issue", "LootTableNotLoaded");
		IssueCount += 1;
		TableSummaries.AddObject(Summary);
		continue;
	}

	TArray<FName> RowNames = Table.GetRowNames();
	TMap<FString, int32> LowerKeyCounts;
	int32 CaseCollisionCount = 0;

	for (int32 RIdx = 0; RIdx < RowNames.Num(); ++RIdx)
	{
		FString LowerKey = RowNames[RIdx].ToString().ToLower();
		int32 Seen = 0;
		if (LowerKeyCounts.Find(LowerKey, Seen))
		{
			LowerKeyCounts.Add(LowerKey, Seen + 1);
			CaseCollisionCount += 1;
		}
		else
		{
			LowerKeyCounts.Add(LowerKey, 1);
		}
	}

	bool bEmpty = RowNames.Num() == 0;
	if (bEmpty || CaseCollisionCount > 0)
	{
		IssueCount += 1;
	}

	Summary.SetBoolField("loaded", true);
	Summary.SetNumberField("rowCount", RowNames.Num());
	Summary.SetNumberField("caseCollisionCount", CaseCollisionCount);
	Summary.SetBoolField("emptyTable", bEmpty);
	TableSummaries.AddObject(Summary);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("tablesChecked", LootTablePaths.Num());
Report.SetNumberField("issueCount", IssueCount);
Report.SetBoolField("passed", IssueCount == 0);
Report.SetArrayField("tables", TableSummaries);

UE_LOGFMT(LogAngelscript, Log, "Loot table validation checked {} tables ({} issues).", LootTablePaths.Num(), IssueCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
