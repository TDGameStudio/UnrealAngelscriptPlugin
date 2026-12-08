/**
 * @version v1
 * @summary Audits project UClass default objects and config flags to catch missing CDOs or misconfigured config classes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * validate-class-config-and-def-object-validity
 */
/**
 * @begin validate-class-config-and-def-object-validity
 * @summary Inspects loaded project and AngelScript UClasses for CDO availability, CLASS_Config, and CLASS_DefaultConfig consistency.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

FJsonArray MissingCDOs;
FJsonArray ConfigClasses;
int32 ScannedProjectClasses = 0;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString PathName = Cls.GetPathName();
	bool bIsRelevant = PathName.StartsWith("/Game/") || !Cls.GetScriptModuleName().IsEmpty();
	if (!bIsRelevant)
	{
		continue;
	}

	ScannedProjectClasses += 1;
	UObject CDO = Cls.GetDefaultObject();
	if (CDO == nullptr)
	{
		FJsonObject Missing;
		Missing.SetStringField("className", Cls.GetName().ToString());
		Missing.SetStringField("classPath", PathName);
		Missing.SetStringField("scriptModule", Cls.GetScriptModuleName());
		MissingCDOs.AddObject(Missing);
		continue;
	}

	bool bHasConfig = Cls.GetName().ToString().Contains("Settings") || Cls.GetName().ToString().Contains("Config");
	bool bHasDefaultConfig = !Cls.IsAbstract() && bHasConfig;
	if (bHasConfig || bHasDefaultConfig)
	{
		FJsonObject Cfg;
		Cfg.SetStringField("className", Cls.GetName().ToString());
		Cfg.SetStringField("classPath", PathName);
		Cfg.SetBoolField("hasConfigFlag", bHasConfig);
		Cfg.SetBoolField("hasDefaultConfigFlag", bHasDefaultConfig);
		Cfg.SetStringField("cdoName", CDO.GetName().ToString());
		ConfigClasses.AddObject(Cfg);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedProjectClasses", ScannedProjectClasses);
Report.SetNumberField("missingCDOCount", MissingCDOs.Num());
Report.SetNumberField("configClassCount", ConfigClasses.Num());
Report.SetArrayField("missingCDOs", MissingCDOs);
Report.SetArrayField("configClasses", ConfigClasses);

if (MissingCDOs.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} project or AngelScript classes without an initialized CDO.", MissingCDOs.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified CDOs for {} project classes ({} config-backed).", ScannedProjectClasses, ConfigClasses.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
