/**
 * @version v1
 * @summary Audits audio and streaming console variables under au.* and s.* namespaces against studio voice-pool and stream-cache baselines.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-audio-and-sound-c-var-configuration
 */
/**
 * @begin check-audio-and-sound-c-var-configuration
 * @summary Queries au.* and s.* console variables to report active audio thread, stream cache, and async loading overrides.
 * @topic CodeMode
 */
TArray<FString> Prefixes;
Prefixes.Add("au.");
Prefixes.Add("s.");

TMap<FString, int32> TotalByPrefix;
TMap<FString, int32> ModifiedByPrefix;
FJsonArray ModifiedEntries;

for (int32 PrefixIdx = 0; PrefixIdx < Prefixes.Num(); ++PrefixIdx)
{
	FString Prefix = Prefixes[PrefixIdx];
	TArray<FConsoleVariableInfo> Vars;
	Console::ListCVars(Prefix, Vars);
	TotalByPrefix.Add(Prefix, Vars.Num());

	int32 ModCount = 0;
	for (int32 Idx = 0; Idx < Vars.Num(); ++Idx)
	{
		FConsoleVariableInfo Info = Vars[Idx];
		if (Info.PriorityName == "SetByConstructor" || Info.StringValue == Info.DefaultStringValue)
		{
			continue;
		}

		ModCount += 1;
		if (ModifiedEntries.Num() < 50)
		{
			FJsonObject Item;
			Item.SetStringField("prefix", Prefix);
			Item.SetStringField("name", Info.Name);
			Item.SetStringField("value", Info.StringValue);
			Item.SetStringField("defaultValue", Info.DefaultStringValue);
			Item.SetStringField("setBy", Info.PriorityName);
			ModifiedEntries.AddObject(Item);
		}
	}
	ModifiedByPrefix.Add(Prefix, ModCount);
}

FJsonObject PrefixSummary;
for (auto& __Pair : TotalByPrefix)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	FJsonObject Stats;
	Stats.SetNumberField("total", Value);
	Stats.SetNumberField("modified", ModifiedByPrefix.Contains(Key) ? ModifiedByPrefix[Key] : 0);
	PrefixSummary.SetObjectField(Key, Stats);
}

FJsonObject Report;
Report.SetObjectField("prefixSummary", PrefixSummary);
Report.SetNumberField("recordedOverrides", ModifiedEntries.Num());
Report.SetArrayField("overrides", ModifiedEntries);

UE_LOGFMT(LogAngelscript, Log, "Audited au.* and s.* CVars; captured {} active configuration overrides.", ModifiedEntries.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
