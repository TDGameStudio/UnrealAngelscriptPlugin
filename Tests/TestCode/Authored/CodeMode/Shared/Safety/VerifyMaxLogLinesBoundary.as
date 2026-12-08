/**
 * @version v1
 * @summary Exercises exact MaxLogLines boundary markers across mixed Log, Warning, and Error severities while preserving JSON output.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:OutputTruncation
 *
 * verify-max-log-lines-boundary
 */
/**
 * @begin verify-max-log-lines-boundary
 * @summary Emits indexed log lines across boundary markers (first, midpoint, cap, overflow) and reports exact counts in SetResultJson.
 * @topic CodeMode
 */
const int32 TotalLines = 128;
int32 InfoCount = 0;
int32 WarnCount = 0;
int32 ErrorCount = 0;

for (int32 LineNumber = 1; LineNumber <= TotalLines; ++LineNumber)
{
	FString Marker = "body";
	if (LineNumber == 1)
	{
		Marker = "first-line";
	}
	else if (LineNumber == 64)
	{
		Marker = "exact-cap-64";
	}
	else if (LineNumber == 65)
	{
		Marker = "first-overflow-65";
	}
	else if (LineNumber == TotalLines)
	{
		Marker = "final-line";
	}

	if ((LineNumber % 16) == 0)
	{
		UE_LOGFMT(LogAngelscript, Error, "BoundaryCheck line={} marker={} severity=error", LineNumber, Marker);
		ErrorCount += 1;
	}
	else if ((LineNumber % 8) == 0)
	{
		UE_LOGFMT(LogAngelscript, Warning, "BoundaryCheck line={} marker={} severity=warning", LineNumber, Marker);
		WarnCount += 1;
	}
	else
	{
		UE_LOGFMT(LogAngelscript, Log, "BoundaryCheck line={} marker={} severity=info", LineNumber, Marker);
		InfoCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalEmittedLines", TotalLines);
Report.SetNumberField("infoCount", InfoCount);
Report.SetNumberField("warnCount", WarnCount);
Report.SetNumberField("errorCount", ErrorCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
