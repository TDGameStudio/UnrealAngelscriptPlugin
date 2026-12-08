/**
 * @version v1
 * @summary Detects stalled EQS FEnvQueryInstance entries lingering in UEnvQueryManager beyond maximum frame-age limits.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EQS
 *
 * detect-stalled-eqs-queries
 */
/**
 * @begin detect-stalled-eqs-queries
 * @summary Checks elapsed execution time and step index of every running EQS query to identify time-sliced queries stuck across frames.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for stalled EQS query audit.");
}

UEnvQueryManager EQSManager = EQSDebug::GetQueryManager(World);
if (EQSManager == nullptr)
{
	Throw("UEnvQueryManager is not available in the current world.");
}

TArray<FEQSRunningQueryInfo> RunningQueries;
EQSDebug::GetRunningQueries(EQSManager, RunningQueries);

const float32 MaxStallSeconds = 0.5f;
const int32 MaxFramesAlive = 15;
FJsonArray StalledQueries;

for (int32 Index = 0; Index < RunningQueries.Num(); ++Index)
{
	FEQSRunningQueryInfo Query = RunningQueries[Index];
	if (Query.ElapsedWallSeconds > MaxStallSeconds || Query.FramesInFlight > MaxFramesAlive)
	{
		FJsonObject Item;
		Item.SetNumberField("queryID", Query.QueryID);
		Item.SetStringField("templateName", Query.QueryTemplateName);
		Item.SetStringField("querier", Query.QuerierActorName);
		Item.SetNumberField("elapsedWallSeconds", Query.ElapsedWallSeconds);
		Item.SetNumberField("framesInFlight", Query.FramesInFlight);
		Item.SetNumberField("currentTestIndex", Query.CurrentTestIndex);
		Item.SetNumberField("totalTestCount", Query.TotalTestCount);
		StalledQueries.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "EQS query #{} ({}) stalled for {} frames ({}s).", Query.QueryID, Query.QueryTemplateName, Query.FramesInFlight, Query.ElapsedWallSeconds);
	}
}

FJsonObject Report;
Report.SetNumberField("runningQueryCount", RunningQueries.Num());
Report.SetNumberField("stalledQueryCount", StalledQueries.Num());
Report.SetArrayField("stalledQueries", StalledQueries);

UE_LOGFMT(LogAngelscript, Log, "EQS stall audit: {} stalled queries out of {} in flight.", StalledQueries.Num(), RunningQueries.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
