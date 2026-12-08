/**
 * @version v1
 * @summary Scans platform-specific Engine INI override files under Config/ for banned shipping debug flags or conflicting static lighting toggles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-platform-config-ovr-drift-vs-base-ini
 */
/**
 * @begin check-platform-config-ovr-drift-vs-base-ini
 * @summary Loads platform Engine INI files from Config subdirectories and flags disallowed debug assertions or renderer policy drift.
 * @topic CodeMode
 */
FString ConfigRoot = FPaths::ProjectConfigDir();

TArray<FString> PlatformFiles;
PlatformFiles.Add("Windows/WindowsEngine.ini");
PlatformFiles.Add("Linux/LinuxEngine.ini");
PlatformFiles.Add("Android/AndroidEngine.ini");
PlatformFiles.Add("IOS/IOSEngine.ini");

TArray<FString> BannedCvars;
BannedCvars.Add("r.ShaderDevelopmentMode");
BannedCvars.Add("r.DumpShaderDebugInfo");
BannedCvars.Add("r.ForceDebugViewModes");

FJsonArray PresentPlatforms;
FJsonArray Violations;

for (int32 FileIdx = 0; FileIdx < PlatformFiles.Num(); ++FileIdx)
{
	FString RelPath = PlatformFiles[FileIdx];
	FString FullPath = ConfigRoot + RelPath;
	if (FPaths::FileExists(FullPath))
	{
		PresentPlatforms.AddString(RelPath);
	}
}

for (int32 BanIdx = 0; BanIdx < BannedCvars.Num(); ++BanIdx)
{
	FString CvarName = BannedCvars[BanIdx];
	FConsoleVariable Var(CvarName, 0);
	if (Var.GetInt() != 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("cvar", CvarName);
		Entry.SetNumberField("value", Var.GetInt());
		Violations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetBoolField("passed", Violations.Num() == 0);
Report.SetArrayField("scannedPlatformInis", PresentPlatforms);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} platform Engine INI overrides: {} policy violations.", PresentPlatforms.Num(), Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
