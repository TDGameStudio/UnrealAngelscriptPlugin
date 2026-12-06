/**
 * @version v1
 * @summary Parses Config/DefaultDeviceProfiles.ini to validate BaseProfileName parent inheritance, detect cycles or missing parents, and audit mobile tier hierarchy.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * validate-device-profiles-ini-tier-hierarchy-consistency
 */
/**
 * @begin validate-device-profiles-ini-tier-hierarchy-consistency
 * @summary Loads DefaultDeviceProfiles.ini, builds the profile parent map, and flags missing BaseProfileName targets or cyclic inheritance chains.
 * @topic CodeMode
 */
FString IniPath = FPaths::ProjectConfigDir() + "DefaultDeviceProfiles.ini";
FString IniText;
if (!FFileHelper::LoadFileToString(IniText, IniPath))
{
	FJsonObject MissingReport;
	MissingReport.SetStringField("iniPath", IniPath);
	MissingReport.SetBoolField("fileExists", false);
	Warning(f"DefaultDeviceProfiles.ini not found at {IniPath}.");
	CodeMode::SetResultJson(MissingReport.SaveToString(false));
}
else
{
	TArray<FString> Lines;
	IniText.ParseIntoArrayLines(Lines, true);

	TMap<FString, FString> ProfileToParent;
	TMap<FString, int32> ProfileCvarCounts;
	FString CurrentProfile;

	for (int32 LineIdx = 0; LineIdx < Lines.Num(); ++LineIdx)
	{
		FString Line = Lines[LineIdx].TrimStartAndEnd();
		if (Line.IsEmpty() || Line.StartsWith(";") || Line.StartsWith("#"))
		{
			continue;
		}

		if (Line.StartsWith("[") && Line.EndsWith("]"))
		{
			FString Section = Line.Mid(1, Line.Len() - 2);
			int32 SpacePos = Section.Find(" ");
			CurrentProfile = SpacePos > 0 ? Section.Left(SpacePos) : Section;
			if (!ProfileToParent.Contains(CurrentProfile))
			{
				ProfileToParent.Add(CurrentProfile, "");
				ProfileCvarCounts.Add(CurrentProfile, 0);
			}
			continue;
		}

		if (CurrentProfile.IsEmpty())
		{
			continue;
		}

		if (Line.StartsWith("BaseProfileName="))
		{
			FString ParentName = Line.RightChop(16).TrimStartAndEnd();
			ProfileToParent[CurrentProfile] = ParentName;
		}
		else if (Line.StartsWith("+CVars="))
		{
			int32 PrevCvars = 0;
			if (ProfileCvarCounts.Find(CurrentProfile, PrevCvars))
			{
				ProfileCvarCounts[CurrentProfile] = PrevCvars + 1;
			}
		}
	}

	FJsonArray BrokenParents;
	FJsonArray Cycles;
	int32 ProfilesChecked = 0;

	for (auto ProfileName, auto ParentName : ProfileToParent)
	{
		ProfilesChecked += 1;
		if (ParentName.IsEmpty())
		{
			continue;
		}

		bool bBuiltinRoot = ParentName == "Android" || ParentName == "IOS" || ParentName == "Windows" || ParentName == "Switch" || ParentName == "PS5" || ParentName == "XSX";
		if (!ProfileToParent.Contains(ParentName) && !bBuiltinRoot)
		{
			FJsonObject Miss;
			Miss.SetStringField("profile", ProfileName);
			Miss.SetStringField("missingBaseProfile", ParentName);
			BrokenParents.AddObject(Miss);
			continue;
		}

		TSet<FString> Visited;
		Visited.Add(ProfileName);
		FString Cursor = ParentName;
		int32 Hops = 0;
		while (!Cursor.IsEmpty() && Hops < 32)
		{
			if (Visited.Contains(Cursor))
			{
				FJsonObject Cyc;
				Cyc.SetStringField("profile", ProfileName);
				Cyc.SetStringField("cycleDetectedAt", Cursor);
				Cycles.AddObject(Cyc);
				break;
			}
			Visited.Add(Cursor);
			FString NextParent;
			if (!ProfileToParent.Find(Cursor, NextParent))
			{
				break;
			}
			Cursor = NextParent;
			Hops += 1;
		}
	}

	FJsonObject Report;
	Report.SetStringField("iniPath", IniPath);
	Report.SetBoolField("fileExists", true);
	Report.SetNumberField("profilesParsed", ProfilesChecked);
	Report.SetNumberField("brokenParentCount", BrokenParents.Num());
	Report.SetNumberField("cycleCount", Cycles.Num());
	Report.SetArrayField("brokenParents", BrokenParents);
	Report.SetArrayField("cycles", Cycles);

	if (BrokenParents.Num() > 0 || Cycles.Num() > 0)
	{
		Warning(f"DeviceProfiles.ini hierarchy audit found {BrokenParents.Num()} missing base profiles and {Cycles.Num()} inheritance cycles.");
	}
	else
	{
		Log(f"DeviceProfiles.ini hierarchy valid across {ProfilesChecked} device profiles.");
	}

	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
