/**
 * @version v1
 * @summary Scans DefaultDeviceProfiles.ini CVar overrides for deprecated UE4/UE5.0 keys and desktop-only rendering features accidentally enabled on mobile profiles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * audit-device-profile-cvar-whitelist-and-deprecated-keys
 */
/**
 * @begin audit-device-profile-cvar-whitelist-and-deprecated-keys
 * @summary Inspects +CVars entries across Android and iOS sections of DefaultDeviceProfiles.ini to flag deprecated CVars and unsupported Lumen or Nanite overrides.
 * @topic CodeMode
 */
FString IniPath = FPaths::ProjectConfigDir() + "DefaultDeviceProfiles.ini";
FString IniText;
bool bLoaded = FFileHelper::LoadFileToString(IniText, IniPath);

TArray<FString> DeprecatedCvars;
DeprecatedCvars.Add("r.MobileHDR32bppMode");
DeprecatedCvars.Add("r.DefaultFeature.Bloom");
DeprecatedCvars.Add("r.AllowStaticLighting");
DeprecatedCvars.Add("r.FastVRam.GBufferA");
DeprecatedCvars.Add("r.Mobile.EnableMovableSpotlights");

TArray<FString> MobileForbiddenPrefixes;
MobileForbiddenPrefixes.Add("r.Lumen.");
MobileForbiddenPrefixes.Add("r.Nanite.");
MobileForbiddenPrefixes.Add("r.RayTracing.");
MobileForbiddenPrefixes.Add("r.VirtualShadowMaps.");

int32 TotalCvarEntries = 0;
int32 DeprecatedHitCount = 0;
int32 MobileUnsafeHitCount = 0;
FJsonArray Findings;

if (bLoaded)
{
	TArray<FString> Lines;
	IniText.ParseIntoArrayLines(Lines, true);
	FString CurrentProfile;
	bool bIsMobileProfile = false;

	for (int32 LineIdx = 0; LineIdx < Lines.Num(); ++LineIdx)
	{
		FString Line = Lines[LineIdx].TrimStartAndEnd();
		if (Line.StartsWith("[") && Line.EndsWith("]"))
		{
			CurrentProfile = Line.Mid(1, Line.Len() - 2);
			bIsMobileProfile = CurrentProfile.Contains("Android") || CurrentProfile.Contains("IOS") || CurrentProfile.Contains("iPhone") || CurrentProfile.Contains("iPad");
			continue;
		}

		if (!Line.StartsWith("+CVars="))
		{
			continue;
		}

		TotalCvarEntries += 1;
		FString Assignment = Line.RightChop(7);
		int32 EqPos = Assignment.Find("=");
		FString CvarName = EqPos > 0 ? Assignment.Left(EqPos).TrimStartAndEnd() : Assignment;
		FString CvarVal = EqPos > 0 ? Assignment.RightChop(EqPos + 1).TrimStartAndEnd() : "";

		if (DeprecatedCvars.Contains(CvarName))
		{
			DeprecatedHitCount += 1;
			FJsonObject Hit;
			Hit.SetStringField("profile", CurrentProfile);
			Hit.SetStringField("cvar", CvarName);
			Hit.SetStringField("value", CvarVal);
			Hit.SetStringField("reason", "deprecated_cvar");
			Findings.AddObject(Hit);
		}

		if (bIsMobileProfile && CvarVal != "0" && CvarVal != "false")
		{
			for (int32 PrefIdx = 0; PrefIdx < MobileForbiddenPrefixes.Num(); ++PrefIdx)
			{
				if (CvarName.StartsWith(MobileForbiddenPrefixes[PrefIdx]))
				{
					MobileUnsafeHitCount += 1;
					FJsonObject UnsafeHit;
					UnsafeHit.SetStringField("profile", CurrentProfile);
					UnsafeHit.SetStringField("cvar", CvarName);
					UnsafeHit.SetStringField("value", CvarVal);
					UnsafeHit.SetStringField("reason", "desktop_only_feature_on_mobile");
					Findings.AddObject(UnsafeHit);
					break;
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetBoolField("iniLoaded", bLoaded);
Report.SetNumberField("totalCvarEntries", TotalCvarEntries);
Report.SetNumberField("deprecatedHitCount", DeprecatedHitCount);
Report.SetNumberField("mobileUnsafeHitCount", MobileUnsafeHitCount);
Report.SetArrayField("findings", Findings);

if (Findings.Num() > 0)
{
	Warning(f"DeviceProfile CVar audit flagged {DeprecatedHitCount} deprecated keys and {MobileUnsafeHitCount} mobile-unsafe rendering CVars.");
}
else
{
	Log(f"DeviceProfile CVar audit passed across {TotalCvarEntries} entries.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
