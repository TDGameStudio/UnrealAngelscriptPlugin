/**
 * @version v1
 * @summary Restores previously snapshotted console variables from CodeMode session state and verifies every value returned to baseline.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ConsoleCVar
 *
 * rollback-session-cvar-preset-snapshot
 */
/**
 * @begin rollback-session-cvar-preset-snapshot
 * @summary Reads the cached CVar rollback snapshot from session state, restores each FConsoleVariable, and reports restoration status.
 * @topic CodeMode
 */
if (!CodeMode::SessionHas("RenderPresetRollbackJson"))
{
	UE_LOGFMT(LogAngelscript, Warning, "No active CVar rollback snapshot found in session state.");
	FJsonObject EmptyReport;
	EmptyReport.SetBoolField("restored", false);
	EmptyReport.SetStringField("reason", "No cached RenderPresetRollbackJson in session.");
	CodeMode::SetResultJson(EmptyReport.SaveToString(false));
}
else
{
	FString ActivePreset = CodeMode::SessionGet("RenderPresetActiveName");
	FString SnapshotText = CodeMode::SessionGet("RenderPresetRollbackJson");

	TArray<FString> TrackedNames;
	TrackedNames.Add("r.ShadowQuality");
	TrackedNames.Add("r.PostProcessAAQuality");
	TrackedNames.Add("r.ScreenPercentage");
	TrackedNames.Add("r.MotionBlurQuality");
	TrackedNames.Add("r.DepthOfFieldQuality");

	FJsonObject SnapshotObj;
	bool bParsed = SnapshotObj.LoadFromString(SnapshotText);
	FJsonArray RestoredEntries;
	int32 RestoredCount = 0;
	int32 MismatchCount = 0;

	for (int32 Index = 0; Index < TrackedNames.Num(); ++Index)
	{
		FString Name = TrackedNames[Index];
		if (!bParsed || !SnapshotObj.HasField(Name))
		{
			continue;
		}

		int32 Baseline = int32(SnapshotObj.GetNumberField(Name));
		FConsoleVariable CVar(Name, Baseline);

		int32 BeforeRollback = CVar.GetInt();
		CVar.SetInt(Baseline);
		int32 AfterRollback = CVar.GetInt();

		if (AfterRollback == Baseline)
		{
			RestoredCount += 1;
		}
		else
		{
			MismatchCount += 1;
			UE_LOGFMT(LogAngelscript, Warning, "CVar {} failed to restore to {}; current value is {}.", Name, Baseline, AfterRollback);
		}

		FJsonObject Item;
		Item.SetStringField("name", Name);
		Item.SetNumberField("before", BeforeRollback);
		Item.SetNumberField("baseline", Baseline);
		Item.SetNumberField("after", AfterRollback);
		RestoredEntries.AddObject(Item);
	}

	CodeMode::SessionSet("RenderPresetActiveName", "");

	FJsonObject Report;
	Report.SetBoolField("restored", MismatchCount == 0);
	Report.SetStringField("previousPreset", ActivePreset);
	Report.SetNumberField("restoredCount", RestoredCount);
	Report.SetNumberField("mismatchCount", MismatchCount);
	Report.SetArrayField("entries", RestoredEntries);

	UE_LOGFMT(LogAngelscript, Log, "Rolled back preset '{}': restored {} CVars with {} mismatches.", ActivePreset, RestoredCount, MismatchCount);
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
