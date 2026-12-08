/**
 * @version v1
 * @summary Audit FNamePool block allocation, entry count, and ANSI/Wide string memory consumption to detect dynamic FName leak spam.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-f-name-pool-memory-usage
 */
/**
 * @begin inspect-f-name-pool-memory-usage
 * @summary Queries MemoryDebug::GetFNamePoolStats() for total ANSI/Wide entries, block count, and pool MB against runtime thresholds.
 * @topic CodeMode
 */
FFNamePoolStats PoolStats = MemoryDebug::GetFNamePoolStats();

int32 AnsiEntryCount = PoolStats.NumAnsiEntries;
int32 WideEntryCount = PoolStats.NumWideEntries;
int32 TotalEntries = AnsiEntryCount + WideEntryCount;
int32 AllocatedBlocks = PoolStats.NumBlocks;
float AllocatedMB = float(PoolStats.TotalAllocatedBytes) / (1024.0f * 1024.0f);

float BudgetMB = 64.0f;
bool bOverBudget = AllocatedMB > BudgetMB || TotalEntries > 1500000;

FJsonObject Report;
Report.SetNumberField("ansiEntries", AnsiEntryCount);
Report.SetNumberField("wideEntries", WideEntryCount);
Report.SetNumberField("totalEntries", TotalEntries);
Report.SetNumberField("allocatedBlocks", AllocatedBlocks);
Report.SetNumberField("allocatedMB", AllocatedMB);
Report.SetNumberField("budgetMB", BudgetMB);
Report.SetBoolField("overBudget", bOverBudget);

if (bOverBudget)
{
	UE_LOGFMT(LogAngelscript, Warning, "FNamePool bloat warning: {} entries consuming {} MB across {} blocks (possible dynamic FName leak).", TotalEntries, AllocatedMB, AllocatedBlocks);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "FNamePool healthy: {} entries ({} ANSI, {} Wide) using {} MB.", TotalEntries, AnsiEntryCount, WideEntryCount, AllocatedMB);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
