/**
 * @summary Merges accumulated multi-turn findings from the SessionId scratchpad into a final JSON report and clears session keys cleanly.
 * @topic CodeMode, GameTest, Shared, Session, CodeModeBind, Status:SupportedNow, Fixture:SharedOnly, Access:Mutate, ExpectedOutcome:ExecPassed, Cap:SessionScratchpad
 */

/**
 * @begin merge-multi-turn-session-findings-and-reset
 * @summary Consolidates stage summaries stored across previous turns, emits a final structured report, and verifies SessionClear removes all keys.
 * @topic CodeMode
 */
bool bHadStageAlpha = CodeMode::SessionHas("stage_alpha_summary");
bool bHadStageBeta = CodeMode::SessionHas("stage_beta_summary");

FString AlphaSummary = bHadStageAlpha ? CodeMode::SessionGet("stage_alpha_summary") : "none";
FString BetaSummary = bHadStageBeta ? CodeMode::SessionGet("stage_beta_summary") : "none";

CodeMode::SessionClear();

bool bAlphaCleared = !CodeMode::SessionHas("stage_alpha_summary");
bool bBetaCleared = !CodeMode::SessionHas("stage_beta_summary");

FJsonObject Report;
Report.SetBoolField("hadStageAlpha", bHadStageAlpha);
Report.SetBoolField("hadStageBeta", bHadStageBeta);
Report.SetStringField("alphaSummary", AlphaSummary);
Report.SetStringField("betaSummary", BetaSummary);
Report.SetBoolField("sessionClearedCleanly", bAlphaCleared && bBetaCleared);

UE_LOGFMT(LogAngelscript, Log, "Merged session summaries (alpha={}, beta={}) and cleared scratchpad.", bHadStageAlpha, bHadStageBeta);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
