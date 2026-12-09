/**
 * @summary Executes memreport -full via ExecAndCapture and parses allocator, texture pool, and UObject section summaries into structured JSON.
 * @topic CodeMode, EditorHost, Editor, CVar, CodeModeEditor, Status:PendingBind, Fixture:EditorSceneLevel, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:RuntimeDeepDebug
 */

/**
 * @begin capture-and-parse-mem-report-full-sections
 * @summary Captures memreport -full console output, identifies major memory report sections, and extracts summary lines for memory triage.
 * @topic CodeMode
 */
FString MemReportText;
bool bExecuted = Console::ExecAndCapture("memreport -full", MemReportText);

TArray<FString> Lines;
MemReportText.ParseIntoArrayLines(Lines, true);

FJsonArray SectionHeaders;
FJsonArray MemoryHighlights;

for (int32 Idx = 0; Idx < Lines.Num(); ++Idx)
{
	FString Line = Lines[Idx].TrimStartAndEnd();
	if (Line.StartsWith("Obj List:") || Line.StartsWith("Memory Stats:") || Line.StartsWith("Listing all textures") || Line.StartsWith("RHI resource memory"))
	{
		FJsonObject Section;
		Section.SetNumberField("line", Idx);
		Section.SetStringField("header", Line);
		SectionHeaders.AddObject(Section);
	}
	else if ((Line.Contains("Process Physical Memory:") || Line.Contains("Process Virtual Memory:") || Line.Contains("Total size:")) && MemoryHighlights.Num() < 25)
	{
		MemoryHighlights.AddString(Line);
	}
}

FJsonObject Report;
Report.SetBoolField("executed", bExecuted);
Report.SetNumberField("totalLines", Lines.Num());
Report.SetNumberField("sectionCount", SectionHeaders.Num());
Report.SetArrayField("sections", SectionHeaders);
Report.SetArrayField("highlights", MemoryHighlights);

UE_LOGFMT(LogAngelscript, Log, "Captured memreport -full: {} lines, {} major sections, {} highlights.", Lines.Num(), SectionHeaders.Num(), MemoryHighlights.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
