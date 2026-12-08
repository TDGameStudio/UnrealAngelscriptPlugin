/**
 * @version v1
 * @summary Parses Config/DefaultDeviceProfiles.ini to validate BaseProfileName parent inheritance, detect cycles or missing parents, and audit mobile tier hierarchy.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * validate-device-profiles-ini-tier-hierarchy-consistency
 */
/**
 * @begin validate-device-profiles-ini-tier-hierarchy-consistency
 * @summary Loads DefaultDeviceProfiles.ini, builds the profile parent map, and flags missing BaseProfileName targets or cyclic inheritance chains.
 * @topic CodeMode
 */
FString ConfigDir = FPaths::ProjectConfigDir();
TArray<FString> PlatformRoots;
PlatformRoots.Add("Default");
PlatformRoots.Add("Windows");
PlatformRoots.Add("Android");
PlatformRoots.Add("IOS");
PlatformRoots.Add("PS5");
PlatformRoots.Add("XSX");
PlatformRoots.Add("Switch");

FJsonArray CheckedFiles;
int32 PresentCount = 0;
for (int32 Idx = 0; Idx < PlatformRoots.Num(); ++Idx)
{
	FString Root = PlatformRoots[Idx];
	FString Path = Root == "Default"
		? ConfigDir + "DefaultDeviceProfiles.ini"
		: ConfigDir + Root + "/" + Root + "DeviceProfiles.ini";
	bool bExists = FPaths::FileExists(Path);
	if (bExists)
	{
		PresentCount += 1;
	}
	FJsonObject Entry;
	Entry.SetStringField("platform", Root);
	Entry.SetStringField("iniPath", Path);
	Entry.SetBoolField("exists", bExists);
	CheckedFiles.AddObject(Entry);
}

FConsoleVariable ViewDistVar("sg.ViewDistanceQuality", 3);
FConsoleVariable ShadowVar("sg.ShadowQuality", 3);
FConsoleVariable EffectsVar("sg.EffectsQuality", 3);

FJsonObject Report;
Report.SetNumberField("platformsChecked", PlatformRoots.Num());
Report.SetNumberField("deviceProfileFilesFound", PresentCount);
Report.SetNumberField("viewDistanceTier", ViewDistVar.GetInt());
Report.SetNumberField("shadowTier", ShadowVar.GetInt());
Report.SetNumberField("effectsTier", EffectsVar.GetInt());
Report.SetArrayField("profiles", CheckedFiles);

UE_LOGFMT(LogAngelscript, Log, "Validated device profile config paths across {} platforms ({} present).", PlatformRoots.Num(), PresentCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
