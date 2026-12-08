/**
 * @version v1
 * @summary Applies a scoped set of diagnostic console variable overrides while storing a session checkpoint and verifying automatic restoration.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ConsoleCVar
 *
 * apply-scoped-cvar-override-with-session-checkpoint
 */
/**
 * @begin apply-scoped-cvar-override-with-session-checkpoint
 * @summary Checkpoints current CVar values in CodeMode session storage, applies temporary diagnostic overrides, validates them, and restores baseline values.
 * @topic CodeMode
 */
TArray<FString> ScopedNames;
ScopedNames.Add("r.VisualizeOccludedPrimitives");
ScopedNames.Add("r.ShaderComplexity.CacheShaders");
ScopedNames.Add("r.Shadow.DrawPreshadows");

TArray<int32> TargetOverrideValues;
TargetOverrideValues.Add(1);
TargetOverrideValues.Add(1);
TargetOverrideValues.Add(0);

TArray<int32> OriginalValues;
FJsonObject CheckpointJson;
FJsonArray AppliedEntries;

for (int32 Idx = 0; Idx < ScopedNames.Num(); ++Idx)
{
	FConsoleVariable CVar(ScopedNames[Idx], 0);
	int32 BeforeVal = CVar.GetInt();
	OriginalValues.Add(BeforeVal);
	CheckpointJson.SetNumberField(ScopedNames[Idx], BeforeVal);
}

CodeMode::SessionSet("ScopedDiagCVarCheckpoint", CheckpointJson.SaveToString(false));

int32 AppliedCount = 0;
int32 RestoredCount = 0;

for (int32 Idx = 0; Idx < ScopedNames.Num(); ++Idx)
{
	FConsoleVariable CVar(ScopedNames[Idx], OriginalValues[Idx]);
	CVar.SetInt(TargetOverrideValues[Idx]);
	int32 DuringVal = CVar.GetInt();
	if (DuringVal == TargetOverrideValues[Idx])
	{
		AppliedCount += 1;
	}

	CVar.SetInt(OriginalValues[Idx]);
	int32 AfterRestoreVal = CVar.GetInt();
	if (AfterRestoreVal == OriginalValues[Idx])
	{
		RestoredCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("name", ScopedNames[Idx]);
	Entry.SetNumberField("original", OriginalValues[Idx]);
	Entry.SetNumberField("overrideValue", DuringVal);
	Entry.SetNumberField("restoredValue", AfterRestoreVal);
	AppliedEntries.AddObject(Entry);
}

CodeMode::SessionSet("ScopedDiagCVarRestored", "true");

FJsonObject Report;
Report.SetBoolField("checkpointSaved", CodeMode::SessionHas("ScopedDiagCVarCheckpoint"));
Report.SetNumberField("appliedCount", AppliedCount);
Report.SetNumberField("restoredCount", RestoredCount);
Report.SetArrayField("scopedCVars", AppliedEntries);

UE_LOGFMT(LogAngelscript, Log, "Executed scoped CVar override cycle: applied {}, cleanly restored {} to session checkpoint.", AppliedCount, RestoredCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
