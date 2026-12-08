/**
 * @version v1
 * @summary Verifies BlueprintEvent override coverage for core lifecycle events across APawn subclasses.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-blueprint-event-override-coverage
 */
/**
 * @begin check-blueprint-event-override-coverage
 * @summary Checks APawn subclasses using FindFunctionByName and IsFunctionImplementedInScript to map ReceiveBeginPlay and ReceivePossessed overrides.
 * @topic CodeMode
 */
TArray<UClass> PawnClasses = UClass::GetAllSubclassesOf(APawn::StaticClass());

FJsonArray CoverageRows;
int32 ScriptBeginPlayCount = 0;
int32 ScriptPossessedCount = 0;

for (int32 Index = 0; Index < PawnClasses.Num(); ++Index)
{
	UClass Cls = PawnClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	bool bIsProjectOrAS = Cls.GetPathName().StartsWith("/Game/") || !Cls.GetScriptModuleName().IsEmpty();
	if (!bIsProjectOrAS)
	{
		continue;
	}

	bool bHasBeginPlayFn = Cls.FindFunctionByName(FName("ReceiveBeginPlay")) != nullptr;
	bool bHasPossessedFn = Cls.FindFunctionByName(FName("ReceivePossessed")) != nullptr;
	bool bBeginPlayInScript = Cls.IsFunctionImplementedInScript(FName("ReceiveBeginPlay"));
	bool bPossessedInScript = Cls.IsFunctionImplementedInScript(FName("ReceivePossessed"));

	if (bBeginPlayInScript)
	{
		ScriptBeginPlayCount += 1;
	}
	if (bPossessedInScript)
	{
		ScriptPossessedCount += 1;
	}

	FJsonObject Row;
	Row.SetStringField("className", Cls.GetName().ToString());
	Row.SetStringField("scriptModule", Cls.GetScriptModuleName());
	Row.SetBoolField("hasBeginPlayFunction", bHasBeginPlayFn);
	Row.SetBoolField("beginPlayImplementedInScript", bBeginPlayInScript);
	Row.SetBoolField("hasPossessedFunction", bHasPossessedFn);
	Row.SetBoolField("possessedImplementedInScript", bPossessedInScript);
	CoverageRows.AddObject(Row);
}

FJsonObject Report;
Report.SetNumberField("auditedPawnClasses", CoverageRows.Num());
Report.SetNumberField("scriptBeginPlayOverrides", ScriptBeginPlayCount);
Report.SetNumberField("scriptPossessedOverrides", ScriptPossessedCount);
Report.SetArrayField("coverage", CoverageRows);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Pawn classes: {} override BeginPlay and {} override Possessed in script.", CoverageRows.Num(), ScriptBeginPlayCount, ScriptPossessedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
