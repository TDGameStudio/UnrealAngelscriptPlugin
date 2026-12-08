/**
 * @version v1
 * @summary Demonstrates structured Log, Warning, Error, CodeMode::Emit, and CodeMode::SetResultJson severity reporting during a class naming check.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:DiagnosticsAndLogging
 *
 * format-diagnostic-logs-and-severity-counts
 */
/**
 * @begin format-diagnostic-logs-and-severity-counts
 * @summary Checks AActor subclass naming prefixes, emits severity-appropriate diagnostic logs, and publishes a structured JSON summary.
 * @topic CodeMode
 */
TArray<UClass> AllRegistered_ActorClasses;
UClass::GetAllClasses(AllRegistered_ActorClasses);
TArray<UClass> ActorClasses;
for (int32 SubIdx = 0; SubIdx < AllRegistered_ActorClasses.Num(); ++SubIdx)
{
	UClass Candidate = AllRegistered_ActorClasses[SubIdx];
	if (Candidate != nullptr && Candidate.IsChildOf(AActor::StaticClass()))
	{
		ActorClasses.Add(Candidate);
	}
}

int32 InfoCount = 0;
int32 WarningCount = 0;
int32 ErrorCount = 0;
FJsonArray Anomalies;

for (int32 Index = 0; Index < ActorClasses.Num(); ++Index)
{
	UClass Cls = ActorClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ClsName = Cls.GetName().ToString();
	if (ClsName.StartsWith("REINST_") || ClsName.StartsWith("TRASHCLASS_"))
	{
		ErrorCount += 1;
		if (ErrorCount <= 5)
		{
			UE_LOGFMT(LogAngelscript, Error, "Transient or reinstanced actor class detected in registry: {}", ClsName);
		}
		if (Anomalies.Num() < 50)
		{
			FJsonObject Item;
			Item.SetStringField("className", ClsName);
			Item.SetStringField("severity", "error");
			Anomalies.AddObject(Item);
		}
	}
	else if (ClsName.StartsWith("SKEL_"))
	{
		WarningCount += 1;
		if (WarningCount <= 5)
		{
			UE_LOGFMT(LogAngelscript, Warning, "Skeleton Blueprint actor class encountered: {}", ClsName);
		}
	}
	else
	{
		InfoCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", ActorClasses.Num());
Report.SetNumberField("infoCount", InfoCount);
Report.SetNumberField("warningCount", WarningCount);
Report.SetNumberField("errorCount", ErrorCount);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Naming hygiene sweep complete: info={}, warnings={}, errors={}.", InfoCount, WarningCount, ErrorCount);
CodeMode::Emit(FString::Format("summary:info={},warn={},err={}", InfoCount, WarningCount, ErrorCount));
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
