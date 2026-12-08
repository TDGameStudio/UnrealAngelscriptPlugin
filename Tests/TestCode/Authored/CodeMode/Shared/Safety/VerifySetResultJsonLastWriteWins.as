/**
 * @version v1
 * @summary Verifies last-write-wins replacement semantics when CodeMode::SetResultJson is called multiple times across execution phases.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ResultChannelPrecedence
 *
 * verify-set-result-json-last-write-wins
 */
/**
 * @begin verify-set-result-json-last-write-wins
 * @summary Publishes an initial draft JSON result and overwrites it with a final verified JSON payload to confirm zero stale fields remain.
 * @topic CodeMode
 */
FJsonObject DraftReport;
DraftReport.SetStringField("phase", "draft");
DraftReport.SetStringField("staleMarker", "must-be-overwritten");
DraftReport.SetNumberField("revision", 1);
CodeMode::SetResultJson(DraftReport.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Published draft JSON payload (revision 1).");

FJsonObject FinalReport;
FinalReport.SetStringField("phase", "final");
FinalReport.SetBoolField("overwroteDraft", true);
FinalReport.SetNumberField("revision", 2);
CodeMode::SetResultJson(FinalReport.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Published final JSON payload (revision 2).");
/** @end */
