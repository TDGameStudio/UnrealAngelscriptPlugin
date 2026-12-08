/**
 * @version v1
 * @summary Exercises MaxOutputChars single-line truncation by constructing and emitting a 64KB diagnostic payload string.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:OutputTruncation
 *
 * truncate-oversized-single-line-log-payload
 */
/**
 * @begin truncate-oversized-single-line-log-payload
 * @summary Builds a 64KB repeated block string and passes it to Warning and CodeMode::Emit to verify character-limit truncation safety.
 * @topic CodeMode
 */
FString Payload = "0123456789ABCDEF-oversized-codemode-payload-segment-";
for (int32 Round = 0; Round < 11; ++Round)
{
	Payload = Payload + Payload;
}

int32 PayloadLength = Payload.Len();
UE_LOGFMT(LogAngelscript, Warning, "Oversized payload preview (len={}): {}", PayloadLength, Payload);
CodeMode::Emit(Payload);

FJsonObject Report;
Report.SetNumberField("generatedCharCount", PayloadLength);
Report.SetBoolField("exceedsTypicalLimit", PayloadLength > 32768);

UE_LOGFMT(LogAngelscript, Log, "Submitted oversized payload of {} chars for truncation verification.", PayloadLength);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
