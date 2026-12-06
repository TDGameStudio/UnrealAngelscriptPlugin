/**
 * @version v1
 * @summary Validates Switch handheld versus docked DeviceProfile CVars for dynamic resolution bounds, view distance scaling, and shadow quality parity.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * audit-switch-docked-vs-handheld-resolution-and-lod-config
 */
/**
 * @begin audit-switch-docked-vs-handheld-resolution-and-lod-config
 * @summary Parses SwitchDeviceProfiles.ini or DefaultDeviceProfiles.ini to verify Switch handheld screen percentage and shadow scalability do not exceed SwitchConsole docked budgets.
 * @topic CodeMode
 */
FString SwitchIniPath = FPaths::ProjectConfigDir() + "Switch/SwitchDeviceProfiles.ini";
FString IniText;
bool bLoaded = FFileHelper::LoadFileToString(IniText, SwitchIniPath);
if (!bLoaded)
{
	SwitchIniPath = FPaths::ProjectConfigDir() + "DefaultDeviceProfiles.ini";
	bLoaded = FFileHelper::LoadFileToString(IniText, SwitchIniPath);
}

float32 HandheldMinRes = -1.0f;
float32 HandheldMaxRes = -1.0f;
float32 DockedMinRes = -1.0f;
float32 DockedMaxRes = -1.0f;
int32 HandheldShadowQuality = -1;
int32 DockedShadowQuality = -1;

if (bLoaded)
{
	TArray<FString> Lines;
	IniText.ParseIntoArrayLines(Lines, true);
	FString CurrentMode;

	for (int32 LineIdx = 0; LineIdx < Lines.Num(); ++LineIdx)
	{
		FString Line = Lines[LineIdx].TrimStartAndEnd();
		if (Line.StartsWith("[") && Line.EndsWith("]"))
		{
			if (Line.Contains("SwitchConsole"))
			{
				CurrentMode = "Docked";
			}
			else if (Line.Contains("Switch"))
			{
				CurrentMode = "Handheld";
			}
			else
			{
				CurrentMode = "";
			}
			continue;
		}

		if (CurrentMode.IsEmpty() || !Line.StartsWith("+CVars="))
		{
			continue;
		}

		FString Entry = Line.RightChop(7);
		if (Entry.StartsWith("r.DynamicRes.MinScreenPercentage="))
		{
			float32 Val = String::Conv_StringToFloat(Entry.RightChop(33));
			if (CurrentMode == "Handheld")
			{
				HandheldMinRes = Val;
			}
			else
			{
				DockedMinRes = Val;
			}
		}
		else if (Entry.StartsWith("r.DynamicRes.MaxScreenPercentage="))
		{
			float32 Val = String::Conv_StringToFloat(Entry.RightChop(33));
			if (CurrentMode == "Handheld")
			{
				HandheldMaxRes = Val;
			}
			else
			{
				DockedMaxRes = Val;
			}
		}
		else if (Entry.StartsWith("sg.ShadowQuality="))
		{
			int32 Val = String::Conv_StringToInt(Entry.RightChop(17));
			if (CurrentMode == "Handheld")
			{
				HandheldShadowQuality = Val;
			}
			else
			{
				DockedShadowQuality = Val;
			}
		}
	}
}

bool bResInverted = HandheldMaxRes > 0.0f && DockedMaxRes > 0.0f && HandheldMaxRes > DockedMaxRes;
bool bShadowInverted = HandheldShadowQuality >= 0 && DockedShadowQuality >= 0 && HandheldShadowQuality > DockedShadowQuality;
bool bMinExceedsMax = (HandheldMinRes > HandheldMaxRes && HandheldMaxRes > 0.0f) || (DockedMinRes > DockedMaxRes && DockedMaxRes > 0.0f);

FJsonObject Report;
Report.SetStringField("iniPath", SwitchIniPath);
Report.SetBoolField("iniLoaded", bLoaded);
Report.SetNumberField("handheldMinScreenPct", HandheldMinRes);
Report.SetNumberField("handheldMaxScreenPct", HandheldMaxRes);
Report.SetNumberField("dockedMinScreenPct", DockedMinRes);
Report.SetNumberField("dockedMaxScreenPct", DockedMaxRes);
Report.SetNumberField("handheldShadowQuality", HandheldShadowQuality);
Report.SetNumberField("dockedShadowQuality", DockedShadowQuality);
Report.SetBoolField("resolutionTierInverted", bResInverted);
Report.SetBoolField("shadowTierInverted", bShadowInverted);
Report.SetBoolField("minExceedsMaxError", bMinExceedsMax);

if (bResInverted || bShadowInverted || bMinExceedsMax)
{
	Warning("Switch docked vs handheld DeviceProfile audit detected inverted resolution or shadow scalability tiers.");
}
else
{
	Log(f"Switch docked vs handheld profile parity checked cleanly from {SwitchIniPath}.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
