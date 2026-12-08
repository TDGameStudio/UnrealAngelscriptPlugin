/**
 * @version v1
 * @summary Tracks multi-turn CodeMode Session step history with a turn counter and automatically resets session state when the max-turn cap is reached.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SessionScratchpad
 *
 * track-multi-turn-session-step-history-and-reset
 */
/**
 * @begin track-multi-turn-session-step-history-and-reset
 * @summary Increments a session turn counter, appends step labels to a semicolon-delimited log, and calls CodeMode::SessionClear at the turn limit.
 * @topic CodeMode
 */
int32 MaxTurns = 5;
int32 PriorTurns = 0;
if (CodeMode::SessionHas("turn_counter"))
{
	FJsonObject TurnObj;
	TurnObj.LoadFromString("{\"v\":" + CodeMode::SessionGet("turn_counter") + "}");
	PriorTurns = int32(TurnObj.GetNumberField("v"));
}
int32 CurrentTurn = PriorTurns + 1;

FString PriorHistory = "";
if (CodeMode::SessionHas("step_history"))
{
	PriorHistory = CodeMode::SessionGet("step_history");
}
FString StepEntry = FString::Format("turn_{}", CurrentTurn);
FString UpdatedHistory = StepEntry;
if (!PriorHistory.IsEmpty())
{
	UpdatedHistory = FString::Format("{};{}", PriorHistory, StepEntry);
}

bool bCleared = false;
if (CurrentTurn >= MaxTurns)
{
	CodeMode::SessionClear();
	bCleared = true;
}
else
{
	CodeMode::SessionSet("turn_counter", FString::Format("{}", CurrentTurn));
	CodeMode::SessionSet("step_history", UpdatedHistory);
}

TArray<FString> HistoryTokens;
UpdatedHistory.ParseIntoArray(HistoryTokens, ";", true);

FJsonArray StepsJson;
for (int32 Index = 0; Index < HistoryTokens.Num(); ++Index)
{
	StepsJson.AddString(HistoryTokens[Index]);
}

FJsonObject Report;
Report.SetNumberField("currentTurn", CurrentTurn);
Report.SetNumberField("maxTurns", MaxTurns);
Report.SetBoolField("sessionCleared", bCleared);
Report.SetNumberField("historyLength", HistoryTokens.Num());
Report.SetArrayField("history", StepsJson);

UE_LOGFMT(LogAngelscript, Log, "Session step history turn {}/{} (cleared={}, entries={}).", CurrentTurn, MaxTurns, bCleared, HistoryTokens.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
