/**
 * @version v1
 * @summary Executes obj refs via ExecAndCapture for a target world or asset object and parses GC reference chains keeping it alive.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-and-parse-obj-refs-leak-trace
 */
/**
 * @begin capture-and-parse-obj-refs-leak-trace
 * @summary Runs obj refs on the current persistent world object via Console::ExecAndCapture and parses root-set retention chains.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
FString TargetName = World != nullptr ? World.GetName() : "Untitled";
FString Command = FString::Format("obj refs name={} shortest", TargetName);

FString RefsOutput;
bool bExecuted = Console::ExecAndCapture(Command, RefsOutput);

TArray<FString> Lines;
RefsOutput.ParseIntoArrayLines(Lines, true);

FJsonArray ChainLines;
int32 RootHolderCount = 0;

for (int32 Idx = 0; Idx < Lines.Num(); ++Idx)
{
	FString Line = Lines[Idx].TrimStartAndEnd();
	if (Line.Contains("is referenced by") || Line.Contains("(root)") || Line.Contains("ReferencingObject"))
	{
		if (Line.Contains("(root)"))
		{
			RootHolderCount += 1;
		}
		if (ChainLines.Num() < 40)
		{
			ChainLines.AddString(Line);
		}
	}
}

FJsonObject Report;
Report.SetBoolField("executed", bExecuted);
Report.SetStringField("command", Command);
Report.SetStringField("targetObject", TargetName);
Report.SetNumberField("rootHolderCount", RootHolderCount);
Report.SetNumberField("capturedChainLines", ChainLines.Num());
Report.SetArrayField("referenceChains", ChainLines);

UE_LOGFMT(LogAngelscript, Log, "Executed '{}': found {} root holders across {} reference chain lines.", Command, RootHolderCount, ChainLines.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
