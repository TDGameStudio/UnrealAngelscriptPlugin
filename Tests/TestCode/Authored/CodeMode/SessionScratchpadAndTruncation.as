/**
 * @version v1
 * @summary Multi-turn SessionId string/JSON scratchpad handoff and oversized log/output truncation guardrails.
 * @topic CodeMode
 * @topic CodeModeBind
 *
 * session-write-turn
 * session-read-and-update-turn
 * session-clear-turn
 * log-and-output-truncation-burst
 */
/**
 * @begin session-write-turn
 * @summary Statements snippet storing pure JSON discovery state in the SessionId scratchpad for follow-up turns.
 * @topic CodeMode
 */
FString CheckpointJson = "{\"stage\":\"scan\",\"candidateCount\":14}";

CodeMode::SessionSet("activeStage", "scan");
CodeMode::SessionSet("checkpointJson", CheckpointJson);

bool bStored = CodeMode::SessionHas("activeStage") && CodeMode::SessionHas("checkpointJson");
CodeMode::SetResultJson("{" + FString::Format("\"stored\":{}", bStored) + "}");
/** @end */
/**
 * @begin session-read-and-update-turn
 * @summary Statements snippet reading prior SessionId scratchpad entries, verifying presence, and advancing state to the next turn.
 * @topic CodeMode
 */
bool bHasStage = CodeMode::SessionHas("activeStage");
FString PriorStage = CodeMode::SessionGet("activeStage");
FString PriorJson = CodeMode::SessionGet("checkpointJson");

CodeMode::SessionSet("activeStage", "filter");

FString NextStage = CodeMode::SessionGet("activeStage");
CodeMode::SetResultJson("{" + FString::Format("\"hadPriorStage\":{},\"priorStage\":\"{}\",\"nextStage\":\"{}\",\"hadCheckpointJson\":{}", bHasStage, PriorStage, NextStage, PriorJson.Len() > 0) + "}");
/** @end */
/**
 * @begin session-clear-turn
 * @summary Statements snippet clearing the active SessionId scratchpad and confirming all keys are removed.
 * @topic CodeMode
 */
CodeMode::SessionClear();

bool bStillPresent = CodeMode::SessionHas("activeStage") || CodeMode::SessionHas("checkpointJson");
CodeMode::SetResultJson("{" + FString::Format("\"cleared\":{}", !bStillPresent) + "}");
/** @end */
/**
 * @begin log-and-output-truncation-burst
 * @summary Statements snippet emitting a large burst of log lines to exercise MaxLogLines and MaxOutputChars truncation safely.
 * @topic CodeMode
 */
for (int32 LineIndex = 0; LineIndex < 300; ++LineIndex)
{
	UE_LOGFMT(LogAngelscript, Log, "Diagnostic burst entry index={} payload=scene-audit-record-padding-sequence", LineIndex);
}
CodeMode::Emit("burst-completed");
/** @end */
