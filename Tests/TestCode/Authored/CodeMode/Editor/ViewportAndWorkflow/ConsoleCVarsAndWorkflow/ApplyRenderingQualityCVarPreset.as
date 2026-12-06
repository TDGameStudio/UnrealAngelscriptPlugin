/**
 * @version v1
 * @summary Applies a named rendering quality CVar preset while caching previous values in CodeMode session state for safe rollback.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ConsoleCVar
 *
 * apply-rendering-quality-cvar-preset
 */
/**
 * @begin apply-rendering-quality-cvar-preset
 * @summary Applies a curated high-clarity rendering CVar preset via FConsoleVariable and saves prior values in session state.
 * @topic CodeMode
 */
FString PresetName = "CaptureHighClarity";
TArray<FString> CVarNames;
CVarNames.Add("r.ShadowQuality");
CVarNames.Add("r.PostProcessAAQuality");
CVarNames.Add("r.ScreenPercentage");
CVarNames.Add("r.MotionBlurQuality");
CVarNames.Add("r.DepthOfFieldQuality");

TArray<int32> TargetValues;
TargetValues.Add(5);
TargetValues.Add(6);
TargetValues.Add(100);
TargetValues.Add(0);
TargetValues.Add(0);

FJsonObject RollbackSnapshot;
FJsonArray AppliedChanges;
int32 ChangedCount = 0;
int32 MissingCount = 0;

for (int32 Index = 0; Index < CVarNames.Num(); ++Index)
{
	FString Name = CVarNames[Index];
	int32 Desired = TargetValues[Index];
	FConsoleVariable CVar(Name);

	if (!CVar.IsValid())
	{
		MissingCount += 1;
		Warning(f"Console variable not found while applying preset {PresetName}: {Name}");
		continue;
	}

	int32 Previous = CVar.GetInt();
	RollbackSnapshot.SetNumberField(Name, Previous);

	if (Previous != Desired)
	{
		CVar.SetInt(Desired);
		ChangedCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("name", Name);
	Entry.SetNumberField("previous", Previous);
	Entry.SetNumberField("applied", CVar.GetInt());
	Entry.SetBoolField("changed", Previous != Desired);
	AppliedChanges.AddObject(Entry);
}

CodeMode::SessionSet("RenderPresetRollbackJson", RollbackSnapshot.SaveToString(false));
CodeMode::SessionSet("RenderPresetActiveName", PresetName);

FJsonObject Report;
Report.SetStringField("preset", PresetName);
Report.SetNumberField("evaluated", CVarNames.Num());
Report.SetNumberField("changed", ChangedCount);
Report.SetNumberField("missing", MissingCount);
Report.SetArrayField("cvars", AppliedChanges);

Log(f"Applied rendering preset '{PresetName}' with {ChangedCount} CVar changes and {MissingCount} missing entries.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
