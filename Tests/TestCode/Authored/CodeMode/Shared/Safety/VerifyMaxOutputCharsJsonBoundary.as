/**
 * @version v1
 * @summary Measures output payload growth near the MaxOutputChars boundary and reports exact character totals in structured JSON.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:OutputTruncation
 *
 * verify-max-output-chars-json-boundary
 */
/**
 * @begin verify-max-output-chars-json-boundary
 * @summary Builds a deterministic 4096-character summary block for CodeMode::Emit while preserving compact metadata in SetResultJson.
 * @topic CodeMode
 */
FString Chunk = "0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF";
FString BuiltPayload = "";
const int32 RepeatCount = 64;

for (int32 Index = 0; Index < RepeatCount; ++Index)
{
	BuiltPayload += Chunk;
}

CodeMode::Emit(BuiltPayload);

FJsonObject Report;
Report.SetNumberField("chunkLength", Chunk.Len());
Report.SetNumberField("repeatCount", RepeatCount);
Report.SetNumberField("emittedPayloadChars", BuiltPayload.Len());
Report.SetBoolField("payloadReachedTargetSize", BuiltPayload.Len() == (Chunk.Len() * RepeatCount));

UE_LOGFMT(LogAngelscript, Log, "Emitted measured payload of {} chars for MaxOutputChars boundary verification.", BuiltPayload.Len());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
