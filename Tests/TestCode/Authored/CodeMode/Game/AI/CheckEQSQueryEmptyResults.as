/**
 * @version v1
 * @summary Audits recent EQS query completions for high failure rates, aborts, or zero surviving items after filtering.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EQS
 *
 * check-eqs-query-empty-results
 */
/**
 * @begin check-eqs-query-empty-results
 * @summary Summarizes completed EQS query outcomes by template and flags templates with elevated failure or empty-result rates.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for EQS query failure audit.");
}

UEnvQueryManager EQSManager = EQSDebug::GetQueryManager(World);
if (EQSManager == nullptr)
{
	Throw("UEnvQueryManager is not initialized in the current world.");
}

TArray<FEQSCompletionSummary> Summaries;
EQSDebug::GetRecentCompletionSummaries(EQSManager, Summaries);

const float32 MaxFailureRate = 0.35f;
int32 TotalCompleted = 0;
int32 TotalFailed = 0;
FJsonArray FailingTemplates;

for (int32 Index = 0; Index < Summaries.Num(); ++Index)
{
	FEQSCompletionSummary Stat = Summaries[Index];
	TotalCompleted += Stat.TotalRuns;
	int32 Unsuccessful = Stat.FailedRuns + Stat.AbortedRuns + Stat.EmptyResultRuns;
	TotalFailed += Unsuccessful;

	float32 FailRate = Stat.TotalRuns > 0 ? float32(Unsuccessful) / float32(Stat.TotalRuns) : 0.0f;
	if (Stat.TotalRuns >= 5 && FailRate > MaxFailureRate)
	{
		FJsonObject Item;
		Item.SetStringField("templateName", Stat.QueryTemplateName);
		Item.SetNumberField("totalRuns", Stat.TotalRuns);
		Item.SetNumberField("failedRuns", Stat.FailedRuns);
		Item.SetNumberField("abortedRuns", Stat.AbortedRuns);
		Item.SetNumberField("emptyResultRuns", Stat.EmptyResultRuns);
		Item.SetNumberField("unsuccessfulRate", FailRate);
		FailingTemplates.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "EQS template {} has {}% unsuccessful runs ({}/{}).", Stat.QueryTemplateName, FailRate * 100.0f, Unsuccessful, Stat.TotalRuns);
	}
}

FJsonObject Report;
Report.SetNumberField("templateCount", Summaries.Num());
Report.SetNumberField("totalCompletedRuns", TotalCompleted);
Report.SetNumberField("totalUnsuccessfulRuns", TotalFailed);
Report.SetNumberField("flaggedTemplateCount", FailingTemplates.Num());
Report.SetArrayField("flaggedTemplates", FailingTemplates);

UE_LOGFMT(LogAngelscript, Log, "EQS failure audit: {}/{} unsuccessful runs, {} templates flagged.", TotalFailed, TotalCompleted, FailingTemplates.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
