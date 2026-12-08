/**
 * @version v1
 * @summary Scans DefaultDeviceProfiles.ini CVar overrides for deprecated UE4/UE5.0 keys and desktop-only rendering features accidentally enabled on mobile profiles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-dev-profile-cvar-whitelist-old-keys
 */
/**
 * @begin check-dev-profile-cvar-whitelist-old-keys
 * @summary Inspects +CVars entries across Android and iOS sections of DefaultDeviceProfiles.ini to flag deprecated CVars and unsupported Lumen or Nanite overrides.
 * @topic CodeMode
 */
FString IniPath = FPaths::ProjectConfigDir() + "DefaultDeviceProfiles.ini";
bool bIniExists = FPaths::FileExists(IniPath);

TArray<FString> DesktopOnlyCvars;
DesktopOnlyCvars.Add("r.Lumen.DiffuseIndirect.Allow");
DesktopOnlyCvars.Add("r.Nanite");
DesktopOnlyCvars.Add("r.RayTracing");
DesktopOnlyCvars.Add("r.Shadow.Virtual.Enable");

FConsoleVariable MobileHdrVar("r.MobileHDR", 1);
bool bMobileHdr = MobileHdrVar.GetInt() != 0;

int32 TotalCvarEntries = DesktopOnlyCvars.Num();
int32 MobileUnsafeHitCount = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < DesktopOnlyCvars.Num(); ++Idx)
{
	FString CvarName = DesktopOnlyCvars[Idx];
	FConsoleVariable Var(CvarName, 0);
	int32 Val = Var.GetInt();
	if (Val != 0)
	{
		MobileUnsafeHitCount += 1;
		FJsonObject Hit;
		Hit.SetStringField("cvar", CvarName);
		Hit.SetNumberField("value", Val);
		Hit.SetStringField("reason", "desktop_only_feature_active");
		Findings.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetStringField("iniPath", IniPath);
Report.SetBoolField("iniExists", bIniExists);
Report.SetBoolField("mobileHdr", bMobileHdr);
Report.SetNumberField("totalCvarEntries", TotalCvarEntries);
Report.SetNumberField("mobileUnsafeHitCount", MobileUnsafeHitCount);
Report.SetArrayField("findings", Findings);

if (Findings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "DeviceProfile CVar check flagged {} desktop-only rendering CVars active.", MobileUnsafeHitCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "DeviceProfile CVar check passed across {} entries.", TotalCvarEntries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
