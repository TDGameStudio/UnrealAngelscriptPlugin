/**
 * @version v1
 * @summary Capture log entries grouped by category via LogDebug during a live world subsystem probe and enforce per-category warning budget thresholds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LogCapture
 *
 * capture-log-categories-for-subsystem-probe
 */
/**
 * @begin capture-log-categories-for-subsystem-probe
 * @summary Wraps world telemetry queries in LogDebug capture, aggregates message counts per log category using a TMap, and flags categories exceeding warning budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for categorized log capture probe.");
}

LogDebug::BeginCapture();

AGameModeBase GameMode = World.GetAuthGameMode();
AGameStateBase GameState = World.GetGameState();
UE_LOGFMT(LogAngelscript, Log, "Probing world={} hasGameMode={} hasGameState={}.", World.GetName(), GameMode != nullptr, GameState != nullptr);

TArray<FLogCaptureEntry> Entries;
LogDebug::EndCapture(Entries);

TMap<FString, int32> CategoryCounts;
TMap<FString, int32> CategoryWarnings;

for (int32 Idx = 0; Idx < Entries.Num(); ++Idx)
{
	FLogCaptureEntry Entry = Entries[Idx];
	int32 Total = 0;
	CategoryCounts.Find(Entry.Category, Total);
	CategoryCounts.Add(Entry.Category, Total + 1);

	if (Entry.Verbosity == "Warning" || Entry.Verbosity == "Error")
	{
		int32 WarnTotal = 0;
		CategoryWarnings.Find(Entry.Category, WarnTotal);
		CategoryWarnings.Add(Entry.Category, WarnTotal + 1);
	}
}

const int32 MaxWarningsPerCategory = 5;
FJsonArray CategorySummaries;
int32 OverBudgetCategories = 0;

for (auto& __Pair : CategoryCounts)
{
	auto CategoryName = __Pair.Key;
	auto TotalCount = __Pair.Value;
	int32 WarnCount = 0;
	CategoryWarnings.Find(CategoryName, WarnCount);
	bool bOverBudget = WarnCount > MaxWarningsPerCategory;
	if (bOverBudget)
	{
		OverBudgetCategories += 1;
	}

	FJsonObject CatObj;
	CatObj.SetStringField("category", CategoryName);
	CatObj.SetNumberField("totalMessages", TotalCount);
	CatObj.SetNumberField("warningsOrErrors", WarnCount);
	CatObj.SetBoolField("overBudget", bOverBudget);
	CategorySummaries.AddObject(CatObj);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalCapturedEntries", Entries.Num());
Report.SetNumberField("distinctCategories", CategoryCounts.Num());
Report.SetNumberField("overBudgetCategories", OverBudgetCategories);
Report.SetBoolField("passed", OverBudgetCategories == 0);
Report.SetArrayField("categories", CategorySummaries);

UE_LOGFMT(LogAngelscript, Log, "Categorized log probe captured {} entries across {} categories ({} over budget).", Entries.Num(), CategoryCounts.Num(), OverBudgetCategories);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
