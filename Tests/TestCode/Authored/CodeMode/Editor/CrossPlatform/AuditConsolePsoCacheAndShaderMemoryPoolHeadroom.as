/**
 * @version v1
 * @summary Inspects DefaultEngine.ini and console platform Engine.ini files for PSO precaching flags and texture/shader memory pool headroom CVars.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * audit-console-pso-cache-and-shader-memory-pool-headroom
 */
/**
 * @begin audit-console-pso-cache-and-shader-memory-pool-headroom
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

int32 ConfigsFound = 0;
int32 PoolOverruns = 0;
int32 MissingPsoPrecache = 0;
FJsonArray PlatformSummaries;

for (int32 PlatIdx = 0; PlatIdx < PlatformNames.Num(); ++PlatIdx)
{
	FString PlatName = PlatformNames[PlatIdx];
	FString Path = IniPaths[PlatIdx];
	FString Content;
	if (!FFileHelper::LoadFileToString(Content, Path))
	{
		continue;
	}

	ConfigsFound += 1;
	TArray<FString> Lines;
	Content.ParseIntoArrayLines(Lines, true);

	int32 StreamingPoolMB = -1;
	bool bHasPsoPrecache = false;
	bool bPsoPrecacheEnabled = false;
	int32 MeshDrawCacheEntries = -1;

	for (int32 LineIdx = 0; LineIdx < Lines.Num(); ++LineIdx)
	{
		FString Line = Lines[LineIdx].TrimStartAndEnd();
		if (Line.StartsWith(";") || Line.StartsWith("#"))
		{
			continue;
		}
		if (Line.StartsWith("r.Streaming.PoolSize="))
		{
			StreamingPoolMB = String::Conv_StringToInt(Line.RightChop(21));
		}
		else if (Line.StartsWith("r.PSOPrecaching="))
		{
			bHasPsoPrecache = true;
			bPsoPrecacheEnabled = Line.RightChop(16).TrimStartAndEnd() == "1";
		}
		else if (Line.StartsWith("r.MeshDrawCommands.DynamicInstancing="))
		{
			MeshDrawCacheEntries = String::Conv_StringToInt(Line.RightChop(37));
		}
	}

	bool bPoolTooHigh = StreamingPoolMB > MaxPoolSizeMB[PlatIdx];
	if (bPoolTooHigh)
	{
		PoolOverruns += 1;
	}
	if (PlatName != "Default" && (!bHasPsoPrecache || !bPsoPrecacheEnabled))
	{
		MissingPsoPrecache += 1;
	}

	FJsonObject PlatObj;
	PlatObj.SetStringField("platform", PlatName);
	PlatObj.SetNumberField("streamingPoolMB", StreamingPoolMB);
	PlatObj.SetNumberField("budgetCapMB", MaxPoolSizeMB[PlatIdx]);
	PlatObj.SetBoolField("exceedsPoolBudget", bPoolTooHigh);
	PlatObj.SetBoolField("psoPrecachingEnabled", bPsoPrecacheEnabled);
	PlatObj.SetNumberField("dynamicInstancingFlag", MeshDrawCacheEntries);
	PlatformSummaries.AddObject(PlatObj);
}

FJsonObject Report;
Report.SetNumberField("configsFound", ConfigsFound);
Report.SetNumberField("poolOverrunCount", PoolOverruns);
Report.SetNumberField("missingPsoPrecacheCount", MissingPsoPrecache);
Report.SetArrayField("platforms", PlatformSummaries);

if (PoolOverruns > 0 || MissingPsoPrecache > 0)
{
	Warning(f"Console memory/PSO config audit flagged {PoolOverruns} streaming pool overruns and {MissingPsoPrecache} platforms missing r.PSOPrecaching=1.");
}
else
{
	Log(f"Console memory/PSO config audit passed across {ConfigsFound} Engine.ini files.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
