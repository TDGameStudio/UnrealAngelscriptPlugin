/**
 * @version v1
 * @summary Audits ECVF_ReadOnly console variables across rendering, GC, streaming, and World Partition domains to identify restart-only settings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-read-only-c-vars-requiring-restart
 */
/**
 * @begin check-read-only-c-vars-requiring-restart
 * @summary Lists ECVF_ReadOnly CVars in r.*, gc.*, s.*, and wp.* prefixes and identifies which ones were configured via INI or Commandline.
 * @topic CodeMode
 */
TArray<FString> Prefixes;
Prefixes.Add("r.");
Prefixes.Add("gc.");
Prefixes.Add("s.");
Prefixes.Add("wp.");

TMap<FString, int32> ReadOnlyByPrefix;
FJsonArray CustomizedReadOnly;
int32 TotalReadOnly = 0;

for (int32 PrefixIdx = 0; PrefixIdx < Prefixes.Num(); ++PrefixIdx)
{
	FString Prefix = Prefixes[PrefixIdx];
	TArray<FConsoleVariableInfo> Vars;
	Console::ListCVars(Prefix, Vars);
	int32 PrefixCount = 0;

	for (int32 Idx = 0; Idx < Vars.Num(); ++Idx)
	{
		FConsoleVariableInfo Info = Vars[Idx];
		if ((Info.Flags & EConsoleVariableFlags::ECVF_ReadOnly) == 0)
		{
			continue;
		}

		PrefixCount += 1;
		TotalReadOnly += 1;

		if (Info.PriorityName != "SetByConstructor")
		{
			if (CustomizedReadOnly.Num() < 60)
			{
				FJsonObject Entry;
				Entry.SetStringField("name", Info.Name);
				Entry.SetStringField("value", Info.StringValue);
				Entry.SetStringField("setBy", Info.PriorityName);
				Entry.SetBoolField("requiresRestartToChange", true);
				CustomizedReadOnly.AddObject(Entry);
			}
		}
	}

	ReadOnlyByPrefix.Add(Prefix, PrefixCount);
}

FJsonObject PrefixSummary;
for (auto& __Pair : ReadOnlyByPrefix)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	PrefixSummary.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("totalReadOnlyCVars", TotalReadOnly);
Report.SetNumberField("customizedReadOnlyCount", CustomizedReadOnly.Num());
Report.SetObjectField("readOnlyByPrefix", PrefixSummary);
Report.SetArrayField("customizedReadOnly", CustomizedReadOnly);

UE_LOGFMT(LogAngelscript, Log, "Found {} ECVF_ReadOnly CVars across r./gc./s./wp.; {} have non-constructor startup values.", TotalReadOnly, CustomizedReadOnly.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
