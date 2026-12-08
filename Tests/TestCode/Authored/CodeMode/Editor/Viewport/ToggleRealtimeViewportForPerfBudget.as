/**
 * @version v1
 * @summary Disables realtime rendering on unfocused background editor viewports to reclaim GPU frame budget while keeping the active pane responsive.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * toggle-realtime-viewport-for-perf-budget
 */
/**
 * @begin toggle-realtime-viewport-for-perf-budget
 * @summary Iterates all level viewport clients and disables realtime updates on non-focused panes to reduce redundant scene rendering overhead.
 * @topic CodeMode
 */
TArray<FLevelEditorViewportClient> Clients = EditorViewport::GetAllLevelViewportClients();
if (Clients.Num() == 0)
{
	Throw("No level editor viewport clients found.");
}

int32 InitiallyRealtime = 0;
int32 DisabledCount = 0;
int32 KeptRealtimeCount = 0;
FJsonArray Actions;

for (int32 Index = 0; Index < Clients.Num(); ++Index)
{
	FLevelEditorViewportClient Client = Clients[Index];
	if (Client == nullptr)
	{
		continue;
	}

	bool bWasRealtime = Client.IsRealtime();
	bool bIsFocused = Client.IsFocused();
	if (bWasRealtime)
	{
		InitiallyRealtime += 1;
	}

	FString ActionTaken = "Unchanged";
	if (bWasRealtime && !bIsFocused)
	{
		Client.SetRealtime(false);
		DisabledCount += 1;
		ActionTaken = "DisabledRealtime";
	}
	else if (bWasRealtime && bIsFocused)
	{
		KeptRealtimeCount += 1;
		ActionTaken = "KeptActiveRealtime";
	}

	FJsonObject Entry;
	Entry.SetNumberField("viewportIndex", Index);
	Entry.SetBoolField("wasRealtime", bWasRealtime);
	Entry.SetBoolField("isFocused", bIsFocused);
	Entry.SetStringField("action", ActionTaken);
	Actions.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalViewports", Clients.Num());
Report.SetNumberField("initiallyRealtime", InitiallyRealtime);
Report.SetNumberField("disabledBackgroundRealtime", DisabledCount);
Report.SetNumberField("keptFocusedRealtime", KeptRealtimeCount);
Report.SetArrayField("viewports", Actions);

UE_LOGFMT(LogAngelscript, Log, "Disabled realtime rendering on {} unfocused viewport(s); {} focused viewport(s) remain realtime.", DisabledCount, KeptRealtimeCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
