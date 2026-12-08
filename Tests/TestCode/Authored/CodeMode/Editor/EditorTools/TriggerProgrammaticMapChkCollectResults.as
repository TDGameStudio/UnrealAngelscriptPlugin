/**
 * @version v1
 * @summary Triggers a programmatic Map Check via FEditorDelegates and FMapCheck on the active editor world and harvests resulting MapCheck issues.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * trigger-programmatic-map-check-and-collect-results
 */
/**
 * @begin trigger-programmatic-map-check-and-collect-results
 * @summary Invokes EditorMapCheck::RunMapCheck on the current world, reads resulting MapCheck FMessageLog findings, and summarizes error counts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for programmatic Map Check.");
}

bool bRanMapCheck = EditorMapCheck::RunMapCheck(World, false);

TArray<FMessageLogEntryInfo> MapCheckResults;
EditorMessageLog::GetMessages(FName("MapCheck"), MapCheckResults);

int32 Errors = 0;
int32 Warnings = 0;
FJsonArray TopIssues;

for (int32 Idx = 0; Idx < MapCheckResults.Num(); ++Idx)
{
	FMessageLogEntryInfo Entry = MapCheckResults[Idx];
	if (Entry.Severity == "Error")
	{
		Errors += 1;
	}
	else if (Entry.Severity == "Warning" || Entry.Severity == "PerformanceWarning")
	{
		Warnings += 1;
	}

	if (TopIssues.Num() < 30)
	{
		FJsonObject Item;
		Item.SetStringField("severity", Entry.Severity);
		Item.SetStringField("message", Entry.MessageText);
		Item.SetStringField("objectPath", Entry.PrimaryObjectPath);
		TopIssues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName());
Report.SetBoolField("mapCheckExecuted", bRanMapCheck);
Report.SetNumberField("totalIssues", MapCheckResults.Num());
Report.SetNumberField("errorCount", Errors);
Report.SetNumberField("warningCount", Warnings);
Report.SetArrayField("issues", TopIssues);

UE_LOGFMT(LogAngelscript, Log, "Programmatic MapCheck on '{}': executed={}, errors={}, warnings={}.", World.GetName(), bRanMapCheck, Errors, Warnings);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
