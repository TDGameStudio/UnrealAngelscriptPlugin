/**
 * @version v1
 * @summary Enumerates all live console variables overridden above default priority via IConsoleManager and groups them by setter source.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-non-default-c-var-overrides
 */
/**
 * @begin check-non-default-c-var-overrides
 * @summary Scans IConsoleManager for every CVar whose priority exceeds ECVF_Default and exports a grouped override audit.
 * @topic CodeMode
 */
TArray<FString> Prefixes;
Prefixes.Add("r.");
Prefixes.Add("sg.");
Prefixes.Add("p.");
Prefixes.Add("net.");
Prefixes.Add("gc.");

TMap<FString, int32> PriorityHistogram;
FJsonArray OverriddenCVars;
int32 TotalInspected = 0;

for (int32 PrefixIdx = 0; PrefixIdx < Prefixes.Num(); ++PrefixIdx)
{
	TArray<FConsoleVariableInfo> Entries;
	Console::ListCVars(Prefixes[PrefixIdx], Entries);
	TotalInspected += Entries.Num();

	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		FConsoleVariableInfo Info = Entries[Index];
		if (Info.PriorityName == "Default" || Info.PriorityName == "Constructor")
		{
			continue;
		}

		if (PriorityHistogram.Contains(Info.PriorityName))
		{
			PriorityHistogram[Info.PriorityName] = PriorityHistogram[Info.PriorityName] + 1;
		}
		else
		{
			PriorityHistogram.Add(Info.PriorityName, 1);
		}

		FJsonObject Item;
		Item.SetStringField("name", Info.Name);
		Item.SetStringField("value", Info.StringValue);
		Item.SetStringField("priority", Info.PriorityName);
		Item.SetBoolField("isCheat", Info.bIsCheat);
		OverriddenCVars.AddObject(Item);
	}
}

FJsonObject HistogramJson;
for (auto PriorityKey, auto CountVal : PriorityHistogram)
{
	HistogramJson.SetNumberField(PriorityKey, CountVal);
}

FJsonObject Report;
Report.SetNumberField("totalInspected", TotalInspected);
Report.SetNumberField("overriddenCount", OverriddenCVars.Num());
Report.SetObjectField("byPriority", HistogramJson);
Report.SetArrayField("overrides", OverriddenCVars);

Log(f"Audited {TotalInspected} CVars across 5 domains and found {OverriddenCVars.Num()} non-default overrides.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
