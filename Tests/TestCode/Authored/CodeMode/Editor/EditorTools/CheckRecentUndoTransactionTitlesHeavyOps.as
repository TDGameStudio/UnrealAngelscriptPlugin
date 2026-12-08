/**
 * @version v1
 * @summary Walks recent UTransBuffer undo transactions to list transaction titles, modified object counts, and flag disproportionately heavy edits.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-recent-undo-transaction-titles-heavy-ops
 */
/**
 * @begin check-recent-undo-transaction-titles-heavy-ops
 * @summary Enumerates recent Editor undo history entries and flags transactions modifying more than 100 objects or consuming over 10 MB.
 * @topic CodeMode
 */
TArray<FTransactionEntryInfo> RecentTransactions;
EditorTransactions::GetRecentTransactions(25, RecentTransactions);

FJsonArray EntryList;
FJsonArray HeavyTransactions;
int32 TotalModifiedObjects = 0;

for (int32 Idx = 0; Idx < RecentTransactions.Num(); ++Idx)
{
	FTransactionEntryInfo Tx = RecentTransactions[Idx];
	float32 TxSizeMB = float32(Tx.MemoryBytes) / (1024.0f * 1024.0f);
	bool bHeavy = Tx.ModifiedObjectCount >= 100 || TxSizeMB >= 10.0f;
	TotalModifiedObjects += Tx.ModifiedObjectCount;

	FJsonObject Row;
	Row.SetNumberField("index", Tx.QueueIndex);
	Row.SetStringField("title", Tx.Title);
	Row.SetStringField("context", Tx.Context);
	Row.SetNumberField("modifiedObjects", Tx.ModifiedObjectCount);
	Row.SetNumberField("memoryMB", TxSizeMB);
	Row.SetBoolField("isHeavy", bHeavy);
	EntryList.AddObject(Row);

	if (bHeavy)
	{
		HeavyTransactions.AddObject(Row);
		UE_LOGFMT(LogAngelscript, Warning, "Heavy undo transaction [{}]: {} objects, {} MB.", Tx.Title, Tx.ModifiedObjectCount, TxSizeMB);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedTransactions", EntryList.Num());
Report.SetNumberField("heavyTransactionCount", HeavyTransactions.Num());
Report.SetNumberField("totalModifiedObjects", TotalModifiedObjects);
Report.SetArrayField("recentTransactions", EntryList);
Report.SetArrayField("heavyTransactions", HeavyTransactions);

UE_LOGFMT(LogAngelscript, Log, "Audited {} recent undo transactions; flagged {} heavy operations.", EntryList.Num(), HeavyTransactions.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
