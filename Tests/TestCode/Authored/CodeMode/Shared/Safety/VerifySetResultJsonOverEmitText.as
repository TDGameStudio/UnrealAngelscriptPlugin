/**
 * @version v1
 * @summary Verifies that CodeMode::SetResultJson establishes the canonical structured result alongside interleaved CodeMode::Emit lines.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ResultChannelPrecedence
 *
 * verify-set-result-json-over-emit-text
 */
/**
 * @begin verify-set-result-json-over-emit-text
 * @summary Emits multiple progress lines via CodeMode::Emit before and after setting structured JSON via CodeMode::SetResultJson.
 * @topic CodeMode
 */
CodeMode::Emit("stage=init status=running");
UE_LOGFMT(LogAngelscript, Log, "Running structured result precedence check.");

FJsonObject CanonicalResult;
CanonicalResult.SetStringField("channel", "SetResultJson");
CanonicalResult.SetBoolField("isCanonical", true);
CanonicalResult.SetNumberField("emittedBeforeJson", 1);
CanonicalResult.SetNumberField("emittedAfterJson", 1);

CodeMode::SetResultJson(CanonicalResult.SaveToString(false));
CodeMode::Emit("stage=finalize status=emitted-after-json");
UE_LOGFMT(LogAngelscript, Log, "Completed Emit vs SetResultJson precedence scenario.");
/** @end */
