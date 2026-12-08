/**
 * @version v1
 * @summary Captures and parses DumpConsoleCommands output to compute namespace histograms across registered console commands and variables.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-and-parse-dump-console-commands-output
 */
/**
 * @begin capture-and-parse-dump-console-commands-output
 * @summary Invokes DumpConsoleCommands via Console::ExecAndCapture and parses prefix distributions and total registered symbol counts.
 * @topic CodeMode
 */
FString RawOutput;
bool bExecuted = Console::ExecAndCapture("DumpConsoleCommands", RawOutput);

TArray<FString> Lines;
RawOutput.ParseIntoArrayLines(Lines, true);

TMap<FString, int32> PrefixHistogram;
int32 ParsedEntryCount = 0;

for (int32 Idx = 0; Idx < Lines.Num(); ++Idx)
{
	FString Line = Lines[Idx].TrimStartAndEnd();
	if (Line.IsEmpty() || Line.StartsWith("DumpConsoleCommands"))
	{
		continue;
	}

	int32 DotPos = Line.Find(".");
	FString NamespaceKey = DotPos > 0 ? Line.Left(DotPos) : "global";
	int32 Prev = PrefixHistogram.Contains(NamespaceKey) ? PrefixHistogram[NamespaceKey] : 0;
	PrefixHistogram.Add(NamespaceKey, Prev + 1);
	ParsedEntryCount += 1;
}

FJsonObject TopNamespaces;
int32 EmittedNamespaces = 0;
for (auto& __Pair : PrefixHistogram)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	if (Value >= 20 || EmittedNamespaces < 25)
	{
		TopNamespaces.SetNumberField(Key, Value);
		EmittedNamespaces += 1;
	}
}

FJsonObject Report;
Report.SetBoolField("executed", bExecuted);
Report.SetNumberField("rawLineCount", Lines.Num());
Report.SetNumberField("parsedCommandCount", ParsedEntryCount);
Report.SetNumberField("distinctNamespaceCount", PrefixHistogram.Num());
Report.SetObjectField("namespaceHistogram", TopNamespaces);

UE_LOGFMT(LogAngelscript, Log, "Captured DumpConsoleCommands: {} entries across {} namespaces.", ParsedEntryCount, PrefixHistogram.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
