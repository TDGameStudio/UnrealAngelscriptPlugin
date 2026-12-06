/**
 * @version v1
 * @summary Tracks multi-turn CodeMode Session step history with a turn counter and automatically resets session state when the max-turn cap is reached.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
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
int32 PriorTurns = CodeMode::SessionHas("turn_counter") ? String::Conv_StringToInt(CodeMode::SessionGet("turn_counter")) : 0;
int32 CurrentTurn = PriorTurns + 1;

FString PriorHistory = CodeMode::SessionHas("step_history") ? CodeMode::SessionGet("step_history") : "";
FString StepEntry = f"turn_{CurrentTurn}";
FString UpdatedHistory = PriorHistory.IsEmpty() ? StepEntry : f"{PriorHistory};{StepEntry}";

bool bCleared = false;
if (CurrentTurn >= MaxTurns)
{
	CodeMode::SessionClear();
	bCleared = true;
}
else
{
	CodeMode::SessionSet("turn_counter", f"{CurrentTurn}");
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

Log(f"Session step history turn {CurrentTurn}/{MaxTurns} (cleared={bCleared}, entries={HistoryTokens.Num()}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
