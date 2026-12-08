/**
 * @version v1
 * @summary Audits Chaos physics console variables under the p.* namespace for non-default solver, sub-stepping, and collision overrides.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-physics-and-chaos-c-var-overrides
 */
/**
 * @begin check-physics-and-chaos-c-var-overrides
 * @summary Scans p.* console variables to report non-default Chaos solver tuning, cheat flags, and provenance layers.
 * @topic CodeMode
 */
TArray<FConsoleVariableInfo> PhysicsCVars;
Console::ListCVars("p.", PhysicsCVars);

int32 NonDefaultCount = 0;
int32 CheatActiveCount = 0;
FJsonArray OverriddenPhysicsVars;

for (int32 Idx = 0; Idx < PhysicsCVars.Num(); ++Idx)
{
	FConsoleVariableInfo Info = PhysicsCVars[Idx];
	if (Info.PriorityName == "SetByConstructor" || Info.StringValue == Info.DefaultStringValue)
	{
		continue;
	}

	NonDefaultCount += 1;
	bool bIsCheat = (Info.Flags & EConsoleVariableFlags::ECVF_Cheat) != 0;
	if (bIsCheat)
	{
		CheatActiveCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "Physics cheat CVar modified: {}={} (setBy={}).", Info.Name, Info.StringValue, Info.PriorityName);
	}

	if (OverriddenPhysicsVars.Num() < 50)
	{
		FJsonObject Row;
		Row.SetStringField("name", Info.Name);
		Row.SetStringField("value", Info.StringValue);
		Row.SetStringField("defaultValue", Info.DefaultStringValue);
		Row.SetStringField("setBy", Info.PriorityName);
		Row.SetBoolField("isCheat", bIsCheat);
		OverriddenPhysicsVars.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetNumberField("totalPhysicsCVars", PhysicsCVars.Num());
Report.SetNumberField("nonDefaultCount", NonDefaultCount);
Report.SetNumberField("activeCheatCount", CheatActiveCount);
Report.SetArrayField("overrides", OverriddenPhysicsVars);

UE_LOGFMT(LogAngelscript, Log, "Audited {} p.* Chaos physics CVars: {} non-default, {} cheat-flagged.", PhysicsCVars.Num(), NonDefaultCount, CheatActiveCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
