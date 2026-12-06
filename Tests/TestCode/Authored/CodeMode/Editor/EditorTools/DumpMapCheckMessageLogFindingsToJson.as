/**
 * @version v1
 * @summary Queries the MapCheck FMessageLog channel to export structured errors, performance warnings, and linked actor object tokens to JSON.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * dump-map-check-message-log-findings-to-json
 */
/**
 * @begin dump-map-check-message-log-findings-to-json
 * @summary Reads all messages from FMessageLog MapCheck, aggregates severity counts, and extracts linked actor/asset paths.
 * @topic CodeMode
 */
TArray<FMessageLogEntryInfo> Entries;
EditorMessageLog::GetMessages(n"MapCheck", Entries);

int32 ErrorCount = 0;
int32 PerfWarningCount = 0;
int32 WarningCount = 0;
int32 InfoCount = 0;
FJsonArray StructuredFindings;

for (int32 Idx = 0; Idx < Entries.Num(); ++Idx)
{
	FMessageLogEntryInfo Entry = Entries[Idx];
	if (Entry.Severity == "Error")
	{
		ErrorCount += 1;
	}
	else if (Entry.Severity == "PerformanceWarning")
	{
		PerfWarningCount += 1;
	}
	else if (Entry.Severity == "Warning")
	{
		WarningCount += 1;
	}
	else
	{
		InfoCount += 1;
	}

	if (StructuredFindings.Num() < 80)
	{
		FJsonObject Row;
		Row.SetStringField("severity", Entry.Severity);
		Row.SetStringField("message", Entry.MessageText);
		Row.SetStringField("linkedObjectPath", Entry.PrimaryObjectPath);
		StructuredFindings.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetStringField("logName", "MapCheck");
Report.SetNumberField("totalMessages", Entries.Num());
Report.SetNumberField("errorCount", ErrorCount);
Report.SetNumberField("performanceWarningCount", PerfWarningCount);
Report.SetNumberField("warningCount", WarningCount);
Report.SetNumberField("infoCount", InfoCount);
Report.SetArrayField("findings", StructuredFindings);

Log(f"Dumped MapCheck FMessageLog: {Entries.Num()} total ({ErrorCount} errors, {PerfWarningCount} perf warnings, {WarningCount} warnings).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
