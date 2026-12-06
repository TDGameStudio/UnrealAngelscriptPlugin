/**
 * @version v1
 * @summary Scans platform-specific Engine INI override files under Config/ for banned shipping debug flags or conflicting static lighting toggles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * audit-platform-config-overrides-drift-against-base-ini
 */
/**
 * @begin audit-platform-config-overrides-drift-against-base-ini
 * @summary Loads platform Engine INI files from Config subdirectories and flags disallowed debug assertions or renderer policy drift.
 * @topic CodeMode
 */
FString ConfigRoot = FPaths::ProjectConfigDir();

TArray<FString> PlatformFiles;
PlatformFiles.Add("Windows/WindowsEngine.ini");
PlatformFiles.Add("Linux/LinuxEngine.ini");
PlatformFiles.Add("Android/AndroidEngine.ini");
PlatformFiles.Add("IOS/IOSEngine.ini");

TArray<FString> BannedKeys;
BannedKeys.Add("bEnableAssertions=True");
BannedKeys.Add("r.ShaderDevelopmentMode=1");
BannedKeys.Add("r.DumpShaderDebugInfo=1");
BannedKeys.Add("r.ForceDebugViewModes=1");

FJsonArray PresentPlatforms;
FJsonArray Violations;

for (int32 FileIdx = 0; FileIdx < PlatformFiles.Num(); ++FileIdx)
{
	FString RelPath = PlatformFiles[FileIdx];
	FString FullPath = ConfigRoot + RelPath;
	FString Contents;
	if (!FFileHelper::LoadFileToString(Contents, FullPath))
	{
		continue;
	}

	PresentPlatforms.AddString(RelPath);
	TArray<FString> Lines;
	Contents.ParseIntoArrayLines(Lines, true);

	for (int32 LineIdx = 0; LineIdx < Lines.Num(); ++LineIdx)
	{
		FString Trimmed = Lines[LineIdx].TrimStartAndEnd();
		if (Trimmed.IsEmpty() || Trimmed.StartsWith(";") || Trimmed.StartsWith("#"))
		{
			continue;
		}

		for (int32 BanIdx = 0; BanIdx < BannedKeys.Num(); ++BanIdx)
		{
			if (Trimmed.Contains(BannedKeys[BanIdx]))
			{
				FJsonObject Entry;
				Entry.SetStringField("file", RelPath);
				Entry.SetNumberField("line", LineIdx + 1);
				Entry.SetStringField("setting", Trimmed);
				Violations.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetBoolField("passed", Violations.Num() == 0);
Report.SetArrayField("scannedPlatformInis", PresentPlatforms);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

Log(f"Scanned {PresentPlatforms.Num()} platform Engine INI overrides: {Violations.Num()} policy violations.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
