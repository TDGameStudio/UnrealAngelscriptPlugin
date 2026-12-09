/**
 * @version v1
 * @summary Validates live rendering, physics, and profiling CVars against a shipping-safety checklist to catch leftover debug overrides.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * validate-shipping-cvar-blacklist-compliance
 */
/**
 * @begin validate-shipping-cvar-blacklist-compliance
 * @summary Audits live CVar flags and debug switches via IConsoleManager to detect cheat flags or GPU dump switches left enabled before packaging.
 * @topic CodeMode
 */
TArray<FString> ForbiddenNonZeroCVars;
ForbiddenNonZeroCVars.Add("r.DumpGPU");
ForbiddenNonZeroCVars.Add("r.ProfileGPU.Root");
ForbiddenNonZeroCVars.Add("r.ShaderDevelopmentMode");
ForbiddenNonZeroCVars.Add("r.CheckForOverflow");
ForbiddenNonZeroCVars.Add("net.PktLag");
ForbiddenNonZeroCVars.Add("net.PktLoss");
ForbiddenNonZeroCVars.Add("p.Chaos.DebugDraw.Enabled");

FJsonArray Violations;
int32 CheckedCount = 0;

for (int32 Index = 0; Index < ForbiddenNonZeroCVars.Num(); ++Index)
{
	FString Name = ForbiddenNonZeroCVars[Index];
	FConsoleVariableInfo Info;
	if (!Console::FindCVar(Name, Info))
	{
		continue;
	}

	CheckedCount += 1;
	if (Info.IntValue != 0)
	{
		FJsonObject Violation;
		Violation.SetStringField("cvar", Name);
		Violation.SetStringField("currentValue", Info.StringValue);
		Violation.SetStringField("priority", Info.PriorityName);
		Violation.SetStringField("reason", "Debug or soak CVar left non-zero.");
		Violations.AddObject(Violation);
		UE_LOGFMT(LogAngelscript, Warning, "Shipping compliance violation: {} = {} ({}).", Name, Info.StringValue, Info.PriorityName);
	}
}

TArray<FConsoleVariableInfo> AllRenderCVars;
Console::ListCVars("r.", AllRenderCVars);
int32 ActiveCheatCVars = 0;
for (int32 Index = 0; Index < AllRenderCVars.Num(); ++Index)
{
	FConsoleVariableInfo Info = AllRenderCVars[Index];
	if (Info.bIsCheat && Info.PriorityName != "Default" && Info.PriorityName != "Constructor")
	{
		ActiveCheatCVars += 1;
	}
}

FJsonObject Report;
Report.SetBoolField("passed", Violations.Num() == 0 && ActiveCheatCVars == 0);
Report.SetNumberField("checkedBlacklistCount", CheckedCount);
Report.SetNumberField("activeRenderCheatOverrides", ActiveCheatCVars);
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Shipping CVar audit checked {} blacklist keys: {} violations, {} active cheat overrides.", CheckedCount, Violations.Num(), ActiveCheatCVars);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
