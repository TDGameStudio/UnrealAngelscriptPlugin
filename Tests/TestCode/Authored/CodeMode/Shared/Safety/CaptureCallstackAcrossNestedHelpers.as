/**
 * @version v1
 * @summary Captures a formatted AngelScript callstack across nested helper frames in FullSource mode to verify stack trace attribution.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CallstackDiagnostics
 *
 * capture-callstack-across-nested-helpers
 */
/**
 * @begin capture-callstack-across-nested-helpers
 * @summary Invokes three nested FullSource helper functions and calls FormatAngelscriptCallstack at the leaf frame.
 * @topic CodeMode
 */
FString CaptureLeafStack(FString Tag)
{
	UE_LOGFMT(LogAngelscript, Log, "Capturing AngelScript callstack at leaf tag={}.", Tag);
	return FormatAngelscriptCallstack();
}

FString EvaluateMiddleFrame(FString Tag, int32 Depth)
{
	if (Depth <= 0)
	{
		return CaptureLeafStack(Tag);
	}
	return EvaluateMiddleFrame(Tag, Depth - 1);
}

void Main()
{
	FString TraceText = EvaluateMiddleFrame("codemode-stack-probe", 2);
	bool bHasLeafFrame = TraceText.Contains("CaptureLeafStack");
	bool bHasMiddleFrame = TraceText.Contains("EvaluateMiddleFrame");

	FJsonObject Report;
	Report.SetBoolField("hasLeafFrame", bHasLeafFrame);
	Report.SetBoolField("hasMiddleFrame", bHasMiddleFrame);
	Report.SetNumberField("traceLength", TraceText.Len());
	Report.SetStringField("callstack", TraceText);

	UE_LOGFMT(LogAngelscript, Log, "Captured callstack ({} chars, leaf={}, middle={}).", TraceText.Len(), bHasLeafFrame, bHasMiddleFrame);
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
