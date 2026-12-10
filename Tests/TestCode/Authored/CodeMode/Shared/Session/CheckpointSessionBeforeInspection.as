/**
 * @summary Persists a serialized JSON checkpoint in the CodeMode session store before executing a high-risk inspection pass.
 * @topic CodeMode, GameTest, Shared, Session, CodeModeBind, Status:SupportedNow, Fixture:SharedOnly, Access:Mutate, ExpectedOutcome:ExecPassed, Cap:SessionIsolation
 */

/**
 * @begin checkpoint-session-before-inspection
 * @summary Writes a JSON checkpoint payload into CodeMode session state, reads it back, and verifies byte-for-byte persistence.
 * @topic CodeMode
 */
FString CheckpointKey = "guardrail::lastSafeCheckpoint";

FJsonObject Checkpoint;
Checkpoint.SetStringField("stage", "pre-inspection");
Checkpoint.SetNumberField("processedActors", 64);
Checkpoint.SetBoolField("mutationAllowed", false);

FString SerializedCheckpoint = Checkpoint.SaveToString(false);
CodeMode::SessionSet(CheckpointKey, SerializedCheckpoint);

FString RestoredCheckpoint = CodeMode::SessionGet(CheckpointKey);
bool bExactMatch = (RestoredCheckpoint == SerializedCheckpoint);

FJsonObject Report;
Report.SetBoolField("checkpointPresent", CodeMode::SessionHas(CheckpointKey));
Report.SetBoolField("roundTripExactMatch", bExactMatch);
Report.SetNumberField("checkpointChars", RestoredCheckpoint.Len());

UE_LOGFMT(LogAngelscript, Log, "Checkpoint persisted ({} chars), exactMatch={}", RestoredCheckpoint.Len(), bExactMatch);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
