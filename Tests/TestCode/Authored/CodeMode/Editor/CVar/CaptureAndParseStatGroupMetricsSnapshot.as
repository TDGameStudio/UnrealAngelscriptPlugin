/**
 * @version v1
 * @summary Captures and parses stat dumpframe and stat group outputs via ExecAndCapture to extract structured game and render timing metrics.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-and-parse-stat-group-metrics-snapshot
 */
/**
 * @begin capture-and-parse-stat-group-metrics-snapshot
 * @summary Runs stat dumpframe -ms=0.5 via Console::ExecAndCapture and parses high-cost thread and scope timings into JSON.
 * @topic CodeMode
 */
FString DumpText;
bool bOk = Console::ExecAndCapture("stat dumpframe -ms=0.5", DumpText);

TArray<FString> Lines;
DumpText.ParseIntoArrayLines(Lines, true);

FJsonArray HotScopes;
int32 ThreadHeaders = 0;

for (int32 Idx = 0; Idx < Lines.Num(); ++Idx)
{
	FString Line = Lines[Idx].TrimStartAndEnd();
	if (Line.Contains("Thread:"))
	{
		ThreadHeaders += 1;
		continue;
	}

	if (Line.Contains("ms") && HotScopes.Num() < 30)
	{
		FJsonObject ScopeEntry;
		ScopeEntry.SetNumberField("lineIndex", Idx);
		ScopeEntry.SetStringField("rawMetric", Line);
		HotScopes.AddObject(ScopeEntry);
	}
}

FJsonObject Report;
Report.SetBoolField("executed", bOk);
Report.SetNumberField("totalLines", Lines.Num());
Report.SetNumberField("threadSections", ThreadHeaders);
Report.SetNumberField("capturedHotScopes", HotScopes.Num());
Report.SetArrayField("hotScopes", HotScopes);

UE_LOGFMT(LogAngelscript, Log, "Captured stat dumpframe: {} lines across {} thread sections, {} hot scopes.", Lines.Num(), ThreadHeaders, HotScopes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
