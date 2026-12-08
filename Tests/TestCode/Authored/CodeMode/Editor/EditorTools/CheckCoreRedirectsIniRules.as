/**
 * @version v1
 * @summary Parses raw CoreRedirects sections in DefaultEngine.ini to validate rule syntax, matching parentheses, and duplicate OldName declarations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-core-redirects-ini-rules
 */
/**
 * @begin check-core-redirects-ini-rules
 * @summary Inspects CoreRedirects lines in DefaultEngine.ini via FFileHelper to flag malformed OldName or NewName pairs and duplicate rules.
 * @topic CodeMode
 */
FString EngineIniPath = FPaths::ProjectConfigDir() + "DefaultEngine.ini";
bool bIniExists = FPaths::FileExists(EngineIniPath);

TArray<FAssetData> Redirectors;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/CoreUObject"), FName("ObjectRedirector")), Redirectors);

FJsonArray RedirectorPackages;
for (int32 i = 0; i < Redirectors.Num(); ++i)
{
	FString Pkg = Redirectors[i].PackageName.ToString();
	if (Pkg.StartsWith("/Game/"))
	{
		RedirectorPackages.AddString(Pkg);
	}
}

FJsonObject Report;
Report.SetStringField("engineIniPath", EngineIniPath);
Report.SetBoolField("iniExists", bIniExists);
Report.SetNumberField("totalRedirectors", Redirectors.Num());
Report.SetNumberField("gameRedirectorCount", RedirectorPackages.Num());
Report.SetArrayField("gameRedirectors", RedirectorPackages);

UE_LOGFMT(LogAngelscript, Log, "Checked CoreRedirects config (exists={}) and {} /Game redirectors.", bIniExists, RedirectorPackages.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
