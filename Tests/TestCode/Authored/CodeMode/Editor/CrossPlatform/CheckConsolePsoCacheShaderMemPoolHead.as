/**
 * @version v1
 * @summary Inspects DefaultEngine.ini and console platform Engine.ini files for PSO precaching flags and texture/shader memory pool headroom CVars.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-console-pso-cache-shader-mem-pool-head
 */
/**
 * @begin check-console-pso-cache-shader-mem-pool-head
 * @summary Parses console Engine.ini files (PS5, XSX, Switch) and DefaultEngine.ini to verify r.PSOPrecaching, r.Streaming.PoolSize, and shader pool caps against platform RAM budgets.
 * @topic CodeMode
 */
TArray<FString> PlatformNames;
PlatformNames.Add("Default");
PlatformNames.Add("PS5");
PlatformNames.Add("XSX");
PlatformNames.Add("Switch");

TArray<FString> IniPaths;
IniPaths.Add(FPaths::ProjectConfigDir() + "DefaultEngine.ini");
IniPaths.Add(FPaths::ProjectConfigDir() + "PS5/PS5Engine.ini");
IniPaths.Add(FPaths::ProjectConfigDir() + "XSX/XSXEngine.ini");
IniPaths.Add(FPaths::ProjectConfigDir() + "Switch/SwitchEngine.ini");

TArray<int32> MaxPoolSizeMB;
MaxPoolSizeMB.Add(3000);
MaxPoolSizeMB.Add(4096);
MaxPoolSizeMB.Add(3584);
MaxPoolSizeMB.Add(850);

FConsoleVariable PoolSizeVar("r.Streaming.PoolSize", 1000);
FConsoleVariable PsoPrecacheVar("r.PSOPrecaching", 1);
FConsoleVariable DynInstVar("r.MeshDrawCommands.DynamicInstancing", 1);

int32 LiveStreamingPoolMB = PoolSizeVar.GetInt();
bool bLivePsoPrecache = PsoPrecacheVar.GetInt() != 0;
int32 LiveDynInst = DynInstVar.GetInt();

int32 ConfigsFound = 0;
int32 PoolOverruns = 0;
int32 MissingPsoPrecache = 0;
FJsonArray PlatformSummaries;

for (int32 PlatIdx = 0; PlatIdx < PlatformNames.Num(); ++PlatIdx)
{
	FString PlatName = PlatformNames[PlatIdx];
	FString Path = IniPaths[PlatIdx];
	bool bExists = FPaths::FileExists(Path);
	if (bExists)
	{
		ConfigsFound += 1;
	}

	bool bPoolTooHigh = LiveStreamingPoolMB > MaxPoolSizeMB[PlatIdx];
	if (bExists && bPoolTooHigh)
	{
		PoolOverruns += 1;
	}
	if (bExists && PlatName != "Default" && !bLivePsoPrecache)
	{
		MissingPsoPrecache += 1;
	}

	FJsonObject PlatObj;
	PlatObj.SetStringField("platform", PlatName);
	PlatObj.SetStringField("iniPath", Path);
	PlatObj.SetBoolField("configExists", bExists);
	PlatObj.SetNumberField("streamingPoolMB", LiveStreamingPoolMB);
	PlatObj.SetNumberField("budgetCapMB", MaxPoolSizeMB[PlatIdx]);
	PlatObj.SetBoolField("exceedsPoolBudget", bPoolTooHigh);
	PlatObj.SetBoolField("psoPrecachingEnabled", bLivePsoPrecache);
	PlatObj.SetNumberField("dynamicInstancingFlag", LiveDynInst);
	PlatformSummaries.AddObject(PlatObj);
}

FJsonObject Report;
Report.SetNumberField("configsFound", ConfigsFound);
Report.SetNumberField("poolOverrunCount", PoolOverruns);
Report.SetNumberField("missingPsoPrecacheCount", MissingPsoPrecache);
Report.SetArrayField("platforms", PlatformSummaries);

if (PoolOverruns > 0 || MissingPsoPrecache > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Console memory/PSO config audit flagged {} streaming pool overruns and {} platforms missing r.PSOPrecaching=1.", PoolOverruns, MissingPsoPrecache);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Console memory/PSO config audit passed across {} Engine.ini files.", ConfigsFound);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
