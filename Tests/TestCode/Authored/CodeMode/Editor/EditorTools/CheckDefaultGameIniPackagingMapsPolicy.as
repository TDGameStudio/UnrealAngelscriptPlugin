/**
 * @version v1
 * @summary Audits DefaultGame.ini ProjectPackagingSettings for IoStore, Pak, shared shader code, build configuration, and non-empty MapsToCook policy.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-default-game-ini-packaging-maps-policy
 */
/**
 * @begin check-default-game-ini-packaging-maps-policy
 * @summary Reads DefaultGame.ini packaging flags and MapsToCook entries via GConfig to enforce shipping release invariants.
 * @topic CodeMode
 */
FString PackagingSection = "/Script/UnrealEd.ProjectPackagingSettings";

bool bUsePakFile = false;
bool bHasPak = Config::GetBool(PackagingSection, "UsePakFile", bUsePakFile, "DefaultGame.ini");

bool bUseIoStore = false;
bool bHasIoStore = Config::GetBool(PackagingSection, "bUseIoStore", bUseIoStore, "DefaultGame.ini");

bool bCookAll = false;
Config::GetBool(PackagingSection, "bCookAll", bCookAll, "DefaultGame.ini");

bool bShareShaderCode = false;
Config::GetBool(PackagingSection, "bShareMaterialShaderCode", bShareShaderCode, "DefaultGame.ini");

FString BuildConfig;
Config::GetString(PackagingSection, "BuildConfiguration", BuildConfig, "DefaultGame.ini");

TArray<FString> MapsToCook;
Config::GetArray(PackagingSection, "MapsToCook", MapsToCook, "DefaultGame.ini");

FJsonArray Violations;
if (!bHasPak || !bUsePakFile)
{
	Violations.AddString("UsePakFile must be enabled in DefaultGame.ini for packaged builds.");
}
if (!bHasIoStore || !bUseIoStore)
{
	Violations.AddString("bUseIoStore should be enabled for UE5 ZenLoader streaming performance.");
}
if (bCookAll)
{
	Violations.AddString("bCookAll=True bloats shipping builds with unreferenced test assets.");
}
if (!bShareShaderCode)
{
	Violations.AddString("bShareMaterialShaderCode is disabled; shader bytecode duplication will increase pak size.");
}
if (MapsToCook.Num() == 0)
{
	Violations.AddString("MapsToCook is empty; packaging will fall back to cooking all maps.");
}

FJsonObject Report;
Report.SetBoolField("passed", Violations.Num() == 0);
Report.SetBoolField("usePakFile", bUsePakFile);
Report.SetBoolField("useIoStore", bUseIoStore);
Report.SetBoolField("cookAll", bCookAll);
Report.SetBoolField("shareMaterialShaderCode", bShareShaderCode);
Report.SetStringField("buildConfiguration", BuildConfig);
Report.SetNumberField("mapsToCookCount", MapsToCook.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "DefaultGame.ini packaging policy found {} violations.", Violations.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Audited DefaultGame.ini packaging policy: {} maps, {} violations.", MapsToCook.Num(), Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
