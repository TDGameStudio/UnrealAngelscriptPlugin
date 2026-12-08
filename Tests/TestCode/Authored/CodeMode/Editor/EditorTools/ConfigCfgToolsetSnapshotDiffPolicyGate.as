/**
 * @version v1
 * @summary Captures a ConfigSettingsToolset baseline snapshot across core INI files in session memory and diffs subsequent edits for policy drift.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * config-settings-toolset-snapshot-diff-and-policy-gate
 */
/**
 * @begin config-settings-toolset-snapshot-diff-and-policy-gate
 * @summary Stores or compares a session baseline of critical project config keys across DefaultEngine.ini and DefaultGame.ini to gate config drift.
 * @topic CodeMode
 */
TArray<FString> TrackedInis;
TArray<FString> TrackedSections;
TArray<FString> TrackedKeys;

TrackedInis.Add("DefaultEngine.ini");
TrackedSections.Add("/Script/Engine.RendererSettings");
TrackedKeys.Add("r.DefaultFeature.AutoExposure");

TrackedInis.Add("DefaultEngine.ini");
TrackedSections.Add("/Script/Engine.RendererSettings");
TrackedKeys.Add("r.DynamicGlobalIlluminationMethod");

TrackedInis.Add("DefaultGame.ini");
TrackedSections.Add("/Script/UnrealEd.ProjectPackagingSettings");
TrackedKeys.Add("bUseIoStore");

TrackedInis.Add("DefaultGame.ini");
TrackedSections.Add("/Script/UnrealEd.ProjectPackagingSettings");
TrackedKeys.Add("BuildConfiguration");

FString SessionKey = "ConfigSettingsToolset.BaselineCaptured";
bool bHasBaseline = CodeMode::SessionHas(SessionKey);

FJsonArray DriftEntries;
int32 KeysTracked = TrackedKeys.Num();

for (int32 i = 0; i < KeysTracked; ++i)
{
	FString CurrentVal;
	Config::GetString(TrackedSections[i], TrackedKeys[i], CurrentVal, TrackedInis[i]);
	FString SlotKey = FString::Format("ConfigSettingsToolset.Key.{}.{}", TrackedInis[i], TrackedKeys[i]);

	if (!bHasBaseline)
	{
		CodeMode::SessionSet(SlotKey, CurrentVal);
	}
	else
	{
		FString BaselineVal = CodeMode::SessionGet(SlotKey);
		if (BaselineVal != CurrentVal)
		{
			FJsonObject Drift;
			Drift.SetStringField("ini", TrackedInis[i]);
			Drift.SetStringField("section", TrackedSections[i]);
			Drift.SetStringField("key", TrackedKeys[i]);
			Drift.SetStringField("baselineValue", BaselineVal);
			Drift.SetStringField("currentValue", CurrentVal);
			DriftEntries.AddObject(Drift);
		}
	}
}

if (!bHasBaseline)
{
	CodeMode::SessionSet(SessionKey, "1");
}

FString ModeLabel = bHasBaseline ? "diff" : "capture";

FJsonObject Report;
Report.SetStringField("mode", ModeLabel);
Report.SetBoolField("passed", !bHasBaseline || DriftEntries.Num() == 0);
Report.SetNumberField("trackedKeyCount", KeysTracked);
Report.SetNumberField("driftCount", DriftEntries.Num());
Report.SetArrayField("drifts", DriftEntries);

UE_LOGFMT(LogAngelscript, Log, "ConfigSettingsToolset governance ({}): {} keys tracked, {} drifts.", ModeLabel, KeysTracked, DriftEntries.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
