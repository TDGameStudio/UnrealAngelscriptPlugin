/**
 * @version v1
 * @summary Traverses FInputBindingManager command contexts to detect conflicting Editor keyboard shortcut chords within the same context.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * detect-editor-keybinding-chord-conflicts
 */
/**
 * @begin detect-editor-keybinding-chord-conflicts
 * @summary Inspects FUICommandInfo active input chords across registered editor contexts and flags duplicate chord assignments.
 * @topic CodeMode
 */
TArray<FName> ContextNames;
InputBindingAudit::GetAllBindingContextNames(ContextNames);

int32 AuditedContexts = 0;
int32 TotalActiveChords = 0;
FJsonArray Conflicts;

for (int32 CtxIdx = 0; CtxIdx < ContextNames.Num(); ++CtxIdx)
{
	FName ContextName = ContextNames[CtxIdx];
	TArray<FCommandChordRecord> Records;
	InputBindingAudit::GetActiveChordsInContext(ContextName, Records);
	if (Records.Num() == 0)
	{
		continue;
	}

	AuditedContexts += 1;
	TMap<FString, FString> ChordToFirstCommand;

	for (int32 RecIdx = 0; RecIdx < Records.Num(); ++RecIdx)
	{
		FCommandChordRecord Rec = Records[RecIdx];
		if (Rec.ChordText.IsEmpty())
		{
			continue;
		}
		TotalActiveChords += 1;

		FString ExistingCmd;
		if (ChordToFirstCommand.Find(Rec.ChordText, ExistingCmd))
		{
			if (ExistingCmd != Rec.CommandName)
			{
				FJsonObject Conflict;
				Conflict.SetStringField("contextName", FString::Format("{}", ContextName));
				Conflict.SetStringField("chord", Rec.ChordText);
				Conflict.SetStringField("firstCommand", ExistingCmd);
				Conflict.SetStringField("conflictingCommand", Rec.CommandName);
				Conflicts.AddObject(Conflict);
			}
		}
		else
		{
			ChordToFirstCommand.Add(Rec.ChordText, Rec.CommandName);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedContexts", AuditedContexts);
Report.SetNumberField("totalActiveChords", TotalActiveChords);
Report.SetNumberField("conflictCount", Conflicts.Num());
Report.SetArrayField("conflicts", Conflicts);

if (Conflicts.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Editor keybinding audit detected {} intra-context shortcut chord conflicts across {} contexts.", Conflicts.Num(), AuditedContexts);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Editor keybinding audit passed: zero conflicts across {} active chords in {} contexts.", TotalActiveChords, AuditedContexts);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
