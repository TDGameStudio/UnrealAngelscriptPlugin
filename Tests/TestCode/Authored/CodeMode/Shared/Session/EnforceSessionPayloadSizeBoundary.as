/**
 * @version v1
 * @summary Tests the SessionId scratchpad payload size boundary by writing a large serialized JSON blob and verifying storage behavior.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SessionScratchpad
 *
 * enforce-session-payload-size-boundary
 */
/**
 * @begin enforce-session-payload-size-boundary
 * @summary Constructs a large repeated string payload, attempts CodeMode::SessionSet, and reports whether the value was stored or bounded cleanly.
 * @topic CodeMode
 */
FString LargeBlock = "session-boundary-chunk-abcdefghij-0123456789-";
for (int32 Round = 0; Round < 10; ++Round)
{
	LargeBlock = LargeBlock + LargeBlock;
}

int32 RequestedBytes = LargeBlock.Len();
CodeMode::SessionSet("oversized_checkpoint", LargeBlock);

bool bHasKey = CodeMode::SessionHas("oversized_checkpoint");
FString StoredBack = bHasKey ? CodeMode::SessionGet("oversized_checkpoint") : "";
int32 StoredBytes = StoredBack.Len();

CodeMode::SessionClear();

FJsonObject Report;
Report.SetNumberField("requestedChars", RequestedBytes);
Report.SetBoolField("keyPresentAfterSet", bHasKey);
Report.SetNumberField("storedChars", StoredBytes);
Report.SetBoolField("exactMatch", StoredBytes == RequestedBytes);

UE_LOGFMT(LogAngelscript, Log, "Session boundary probe requested={} chars, stored={} chars (present={}).", RequestedBytes, StoredBytes, bHasKey);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
