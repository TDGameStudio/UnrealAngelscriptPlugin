/**
 * @version v1
 * @summary Compares live IConsoleManager CVar values against SystemSettings and ConsoleVariables sections in DefaultEngine.ini to detect runtime drift.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * compare-live-cvars-against-default-engine-ini
 */
/**
 * @begin compare-live-cvars-against-default-engine-ini
 * @summary Reads DefaultEngine.ini CVar sections through GConfig and reports every key whose live runtime value diverges from config.
 * @topic CodeMode
 */
TArray<FString> Sections;
Sections.Add("SystemSettings");
Sections.Add("ConsoleVariables");

FJsonArray DriftEntries;
FJsonArray MissingInRuntime;
int32 TotalChecked = 0;

for (int32 SecIdx = 0; SecIdx < Sections.Num(); ++SecIdx)
{
	FString SectionName = Sections[SecIdx];
	TArray<FString> Lines;
	if (!Config::GetSection(SectionName, Lines, "DefaultEngine.ini"))
	{
		UE_LOGFMT(LogAngelscript, Warning, "Section [{}] not found in DefaultEngine.ini.", SectionName);
		continue;
	}

	for (int32 LineIdx = 0; LineIdx < Lines.Num(); ++LineIdx)
	{
		FString Line = Lines[LineIdx].TrimStartAndEnd();
		int32 EqPos = Line.Find("=");
		if (EqPos <= 0)
		{
			continue;
		}

		FString Key = Line.Left(EqPos).TrimStartAndEnd();
		FString ExpectedVal = Line.Mid(EqPos + 1).TrimStartAndEnd();
		TotalChecked += 1;

		FConsoleVariableInfo LiveInfo;
		if (!Console::FindCVar(Key, LiveInfo))
		{
			MissingInRuntime.AddString(Key);
			continue;
		}

		if (LiveInfo.StringValue != ExpectedVal)
		{
			FJsonObject Drift;
			Drift.SetStringField("section", SectionName);
			Drift.SetStringField("cvar", Key);
			Drift.SetStringField("iniValue", ExpectedVal);
			Drift.SetStringField("liveValue", LiveInfo.StringValue);
			Drift.SetStringField("livePriority", LiveInfo.PriorityName);
			DriftEntries.AddObject(Drift);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedIniKeys", TotalChecked);
Report.SetNumberField("driftCount", DriftEntries.Num());
Report.SetNumberField("missingRuntimeCount", MissingInRuntime.Num());
Report.SetArrayField("drifts", DriftEntries);
Report.SetArrayField("missingInRuntime", MissingInRuntime);

UE_LOGFMT(LogAngelscript, Log, "Checked {} DefaultEngine.ini CVars: {} drifted, {} not registered.", TotalChecked, DriftEntries.Num(), MissingInRuntime.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
