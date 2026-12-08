/**
 * @version v1
 * @summary Audit Low-Level Memory (LLM) tracker tag allocations across major engine subsystems against per-tag megabyte budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-llm-tag-memory-budget
 */
/**
 * @begin inspect-llm-tag-memory-budget
 * @summary Queries MemoryDebug::GetLLMTagStats() for subsystem memory tags and flags any tag exceeding its configured megabyte threshold.
 * @topic CodeMode
 */
TMap<FString, int64> TagBytes;
MemoryDebug::GetLLMTagStats(TagBytes);

TMap<FString, float> TagBudgetsMB;
TagBudgetsMB.Add("Textures", 1024.0f);
TagBudgetsMB.Add("Meshes", 512.0f);
TagBudgetsMB.Add("UObject", 256.0f);
TagBudgetsMB.Add("Animation", 256.0f);
TagBudgetsMB.Add("Audio", 256.0f);
TagBudgetsMB.Add("Physics", 192.0f);
TagBudgetsMB.Add("UI", 128.0f);
TagBudgetsMB.Add("Networking", 64.0f);

float BytesPerMB = 1024.0f * 1024.0f;
FJsonArray TagRows;
FJsonArray OverBudgetTags;
float TotalTrackedMB = 0.0f;

for (auto& __Pair : TagBytes)
{
	auto TagName = __Pair.Key;
	auto Bytes = __Pair.Value;
	float UsedMB = float(Bytes) / BytesPerMB;
	TotalTrackedMB += UsedMB;

	bool bHasBudget = TagBudgetsMB.Contains(TagName);
	float BudgetMB = bHasBudget ? TagBudgetsMB[TagName] : 0.0f;
	bool bExceeded = bHasBudget && UsedMB > BudgetMB;

	FJsonObject Row;
	Row.SetStringField("tag", TagName);
	Row.SetNumberField("usedMB", UsedMB);
	Row.SetNumberField("budgetMB", BudgetMB);
	Row.SetBoolField("overBudget", bExceeded);
	TagRows.AddObject(Row);

	if (bExceeded)
	{
		OverBudgetTags.AddString(FString::Format("{} ({} MB > {} MB)", TagName, UsedMB, BudgetMB));
	}
}

FJsonObject Report;
Report.SetNumberField("trackedTagCount", TagBytes.Num());
Report.SetNumberField("totalTrackedMB", TotalTrackedMB);
Report.SetNumberField("overBudgetTagCount", OverBudgetTags.Num());
Report.SetArrayField("overBudgetTags", OverBudgetTags);
Report.SetArrayField("tags", TagRows);

if (OverBudgetTags.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "LLM tag budget audit found {} subsystems over budget (total tracked {} MB).", OverBudgetTags.Num(), TotalTrackedMB);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "LLM tag budget audit passed across {} tags ({} MB total tracked).", TagBytes.Num(), TotalTrackedMB);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
