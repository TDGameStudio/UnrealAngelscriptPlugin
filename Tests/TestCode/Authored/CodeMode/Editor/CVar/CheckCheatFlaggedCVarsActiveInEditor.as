/**
 * @version v1
 * @summary Audits ECVF_Cheat console variables across rendering, animation, physics, networking, and effects domains for active overrides.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-cheat-flagged-c-vars-active-in-editor
 */
/**
 * @begin check-cheat-flagged-c-vars-active-in-editor
 * @summary Scans major subsystem prefixes for ECVF_Cheat CVars that have been altered from default values and flags shipping risks.
 * @topic CodeMode
 */
TArray<FString> SubsystemPrefixes;
SubsystemPrefixes.Add("r.");
SubsystemPrefixes.Add("a.");
SubsystemPrefixes.Add("p.");
SubsystemPrefixes.Add("net.");
SubsystemPrefixes.Add("fx.");

TMap<FString, int32> ActiveCheatsByDomain;
FJsonArray ActiveCheatList;
int32 TotalCheatCVars = 0;
int32 ModifiedCheatCVars = 0;

for (int32 PrefixIdx = 0; PrefixIdx < SubsystemPrefixes.Num(); ++PrefixIdx)
{
	FString Prefix = SubsystemPrefixes[PrefixIdx];
	TArray<FConsoleVariableInfo> Vars;
	Console::ListCVars(Prefix, Vars);
	int32 DomainModified = 0;

	for (int32 Idx = 0; Idx < Vars.Num(); ++Idx)
	{
		FConsoleVariableInfo Info = Vars[Idx];
		bool bIsCheat = (Info.Flags & EConsoleVariableFlags::ECVF_Cheat) != 0;
		if (!bIsCheat)
		{
			continue;
		}

		TotalCheatCVars += 1;
		bool bModified = Info.PriorityName != "SetByConstructor" && Info.StringValue != Info.DefaultStringValue;
		if (!bModified)
		{
			continue;
		}

		ModifiedCheatCVars += 1;
		DomainModified += 1;
		UE_LOGFMT(LogAngelscript, Warning, "Active ECVF_Cheat override detected: {}={} (default={}, setBy={}).", Info.Name, Info.StringValue, Info.DefaultStringValue, Info.PriorityName);

		if (ActiveCheatList.Num() < 50)
		{
			FJsonObject Item;
			Item.SetStringField("domain", Prefix);
			Item.SetStringField("name", Info.Name);
			Item.SetStringField("value", Info.StringValue);
			Item.SetStringField("defaultValue", Info.DefaultStringValue);
			Item.SetStringField("setBy", Info.PriorityName);
			ActiveCheatList.AddObject(Item);
		}
	}

	ActiveCheatsByDomain.Add(Prefix, DomainModified);
}

FJsonObject DomainCounts;
for (auto& __Pair : ActiveCheatsByDomain)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	DomainCounts.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("totalCheatCVars", TotalCheatCVars);
Report.SetNumberField("modifiedCheatCount", ModifiedCheatCVars);
Report.SetObjectField("modifiedByDomain", DomainCounts);
Report.SetArrayField("activeCheats", ActiveCheatList);

UE_LOGFMT(LogAngelscript, Log, "Audited {} ECVF_Cheat CVars; {} are actively modified in this Editor session.", TotalCheatCVars, ModifiedCheatCVars);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
