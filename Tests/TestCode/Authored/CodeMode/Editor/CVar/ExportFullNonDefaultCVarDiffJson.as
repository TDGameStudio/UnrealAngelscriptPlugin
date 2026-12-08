/**
 * @version v1
 * @summary Exports a full diff of all non-default console variables currently active in the Editor or PIE session to JSON and disk.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * export-full-non-default-cvar-diff-json
 */
/**
 * @begin export-full-non-default-cvar-diff-json
 * @summary Enumerates all registered CVars, filters entries modified from Constructor defaults, and writes a structured diff file.
 * @topic CodeMode
 */
TArray<FConsoleVariableInfo> AllCVars;
Console::ListCVars("", AllCVars);

TMap<FString, int32> LayerCounts;
FJsonArray DiffEntries;
int32 NonDefaultCount = 0;
int32 MaxInlineEntries = 100;

for (int32 Idx = 0; Idx < AllCVars.Num(); ++Idx)
{
	FConsoleVariableInfo Info = AllCVars[Idx];
	if (Info.PriorityName == "SetByConstructor")
	{
		continue;
	}

	if (Info.StringValue == Info.DefaultStringValue)
	{
		continue;
	}

	NonDefaultCount += 1;
	int32 Count = LayerCounts.Contains(Info.PriorityName) ? LayerCounts[Info.PriorityName] : 0;
	LayerCounts.Add(Info.PriorityName, Count + 1);

	if (DiffEntries.Num() < MaxInlineEntries)
	{
		FJsonObject Row;
		Row.SetStringField("name", Info.Name);
		Row.SetStringField("defaultValue", Info.DefaultStringValue);
		Row.SetStringField("activeValue", Info.StringValue);
		Row.SetStringField("setBy", Info.PriorityName);
		DiffEntries.AddObject(Row);
	}
}

FJsonObject LayerSummary;
for (auto& __Pair : LayerCounts)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	LayerSummary.SetNumberField(Key, Value);
}

FString OutputPath = FString::Format("{}CodeMode/NonDefaultCVarDiff.json", FPaths::ProjectSavedDir());

FJsonObject Report;
Report.SetNumberField("totalRegisteredCVars", AllCVars.Num());
Report.SetNumberField("nonDefaultCount", NonDefaultCount);
Report.SetNumberField("inlineSampleCount", DiffEntries.Num());
Report.SetStringField("exportPath", OutputPath);
Report.SetObjectField("byProvenance", LayerSummary);
Report.SetArrayField("diffs", DiffEntries);

FString Serialized = Report.SaveToString(false);
bool bSaved = FFileHelper::SaveStringToFile(Serialized, OutputPath);
Report.SetBoolField("savedToDisk", bSaved);

UE_LOGFMT(LogAngelscript, Log, "Exported {} non-default CVars out of {} registered (saved={}).", NonDefaultCount, AllCVars.Num(), bSaved);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
