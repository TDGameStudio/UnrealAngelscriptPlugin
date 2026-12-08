/**
 * @version v1
 * @summary Queries LightingResults and PIE FMessageLog channels to surface unbuilt lighting warnings, lightmap UV overlaps, and runtime PIE errors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * dump-lighting-results-and-pie-message-logs
 */
/**
 * @begin dump-lighting-results-and-pie-message-logs
 * @summary Reads LightingResults and PIE message logs, counts overlapping UV and Accessed None issues, and emits a structured summary.
 * @topic CodeMode
 */
TArray<FMessageLogEntryInfo> LightingEntries;
EditorMessageLog::GetMessages(FName("LightingResults"), LightingEntries);

TArray<FMessageLogEntryInfo> PieEntries;
EditorMessageLog::GetMessages(FName("PIE"), PieEntries);

int32 OverlappingUvWarnings = 0;
int32 AccessedNoneErrors = 0;
FJsonArray LightingSamples;
FJsonArray PieSamples;

for (int32 Idx = 0; Idx < LightingEntries.Num(); ++Idx)
{
	FMessageLogEntryInfo Entry = LightingEntries[Idx];
	if (Entry.MessageText.Contains("overlapping UVs"))
	{
		OverlappingUvWarnings += 1;
	}
	if (LightingSamples.Num() < 30)
	{
		FJsonObject Row;
		Row.SetStringField("severity", Entry.Severity);
		Row.SetStringField("message", Entry.MessageText);
		Row.SetStringField("object", Entry.PrimaryObjectPath);
		LightingSamples.AddObject(Row);
	}
}

for (int32 Idx = 0; Idx < PieEntries.Num(); ++Idx)
{
	FMessageLogEntryInfo Entry = PieEntries[Idx];
	if (Entry.MessageText.Contains("Accessed None"))
	{
		AccessedNoneErrors += 1;
	}
	if (PieSamples.Num() < 30)
	{
		FJsonObject Row;
		Row.SetStringField("severity", Entry.Severity);
		Row.SetStringField("message", Entry.MessageText);
		Row.SetStringField("object", Entry.PrimaryObjectPath);
		PieSamples.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetNumberField("lightingMessageCount", LightingEntries.Num());
Report.SetNumberField("overlappingUvWarnings", OverlappingUvWarnings);
Report.SetNumberField("pieMessageCount", PieEntries.Num());
Report.SetNumberField("accessedNoneErrors", AccessedNoneErrors);
Report.SetArrayField("lightingResults", LightingSamples);
Report.SetArrayField("pieMessages", PieSamples);

UE_LOGFMT(LogAngelscript, Log, "LightingResults={} (overlapping UVs={}), PIE={} (Accessed None={}).", LightingEntries.Num(), OverlappingUvWarnings, PieEntries.Num(), AccessedNoneErrors);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
