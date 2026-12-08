/**
 * @version v1
 * @summary Audits ECVF_Scalability console variables across major engine prefixes and flags any overridden outside Scalability priority.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-scale-flagged-c-vars-across-subsystems
 */
/**
 * @begin check-scale-flagged-c-vars-across-subsystems
 * @summary Enumerates ECVF_Scalability CVars across r.*, a.*, fx.*, s.*, and wp.* to detect manual overrides fighting scalability presets.
 * @topic CodeMode
 */
TArray<FString> Domains;
Domains.Add("r.");
Domains.Add("a.");
Domains.Add("fx.");
Domains.Add("s.");
Domains.Add("wp.");

int32 TotalScalabilityVars = 0;
int32 HijackedCount = 0;
FJsonArray HijackedVars;
TMap<FString, int32> ScalabilityCountByDomain;

for (int32 DomainIdx = 0; DomainIdx < Domains.Num(); ++DomainIdx)
{
	FString Prefix = Domains[DomainIdx];
	TArray<FConsoleVariableInfo> Vars;
	Console::ListCVars(Prefix, Vars);
	int32 DomainScalabilityCount = 0;

	for (int32 Idx = 0; Idx < Vars.Num(); ++Idx)
	{
		FConsoleVariableInfo Info = Vars[Idx];
		if ((Info.Flags & EConsoleVariableFlags::ECVF_Scalability) == 0)
		{
			continue;
		}

		DomainScalabilityCount += 1;
		TotalScalabilityVars += 1;

		bool bHijacked = (Info.PriorityName != "SetByConstructor" && Info.PriorityName != "SetByScalability");
		if (bHijacked)
		{
			HijackedCount += 1;
			if (HijackedVars.Num() < 50)
			{
				FJsonObject Row;
				Row.SetStringField("name", Info.Name);
				Row.SetStringField("value", Info.StringValue);
				Row.SetStringField("setBy", Info.PriorityName);
				HijackedVars.AddObject(Row);
			}
		}
	}

	ScalabilityCountByDomain.Add(Prefix, DomainScalabilityCount);
}

FJsonObject DomainBreakdown;
for (auto& __Pair : ScalabilityCountByDomain)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	DomainBreakdown.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("totalScalabilityCVars", TotalScalabilityVars);
Report.SetNumberField("overriddenOutsideScalability", HijackedCount);
Report.SetObjectField("byDomain", DomainBreakdown);
Report.SetArrayField("hijackedCVars", HijackedVars);

UE_LOGFMT(LogAngelscript, Log, "Audited {} ECVF_Scalability CVars; {} are overridden outside SetByScalability.", TotalScalabilityVars, HijackedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
