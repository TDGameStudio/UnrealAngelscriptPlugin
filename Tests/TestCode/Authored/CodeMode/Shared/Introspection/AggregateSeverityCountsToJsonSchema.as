/**
 * @version v1
 * @summary Audits registered UClass naming prefixes and transient compilation artifacts (SKEL_, REINST_) into a normalized severity-counted JSON schema.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * aggregate-severity-counts-to-json-schema
 */
/**
 * @begin aggregate-severity-counts-to-json-schema
 * @summary Checks UClass::GetAllClasses for SKEL_, REINST_, and TRASHCLASS_ artifacts and emits a versioned schema with severity buckets.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

int32 ErrorCount = 0;
int32 WarningCount = 0;
int32 InfoCount = 0;
FJsonArray Findings;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString Name = Cls.GetName().ToString();
	if (Name.StartsWith("REINST_") || Name.StartsWith("TRASHCLASS_"))
	{
		ErrorCount += 1;
		if (Findings.Num() < 35)
		{
			FJsonObject Finding;
			Finding.SetStringField("severity", "error");
			Finding.SetStringField("code", "STALE_REINST_CLASS");
			Finding.SetStringField("className", Name);
			Finding.SetStringField("path", Cls.GetPathName());
			Findings.AddObject(Finding);
		}
	}
	else if (Name.StartsWith("SKEL_"))
	{
		WarningCount += 1;
		if (Findings.Num() < 35)
		{
			FJsonObject Finding;
			Finding.SetStringField("severity", "warning");
			Finding.SetStringField("code", "SKELETON_CLASS_PRESENT");
			Finding.SetStringField("className", Name);
			Finding.SetStringField("path", Cls.GetPathName());
			Findings.AddObject(Finding);
		}
	}
	else
	{
		InfoCount += 1;
	}
}

FJsonObject SeverityCounts;
SeverityCounts.SetNumberField("error", ErrorCount);
SeverityCounts.SetNumberField("warning", WarningCount);
SeverityCounts.SetNumberField("info", InfoCount);

FJsonObject Report;
Report.SetStringField("schemaVersion", "1.0");
Report.SetNumberField("scannedClasses", AllClasses.Num());
Report.SetObjectField("severityCounts", SeverityCounts);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Normalized class hygiene audit: {} errors, {} warnings, {} clean classes.", ErrorCount, WarningCount, InfoCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
