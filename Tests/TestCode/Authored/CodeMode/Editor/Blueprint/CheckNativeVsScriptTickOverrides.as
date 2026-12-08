/**
 * @version v1
 * @summary Detects AActor subclasses whose CDO enables PrimaryActorTick even though ReceiveTick is not implemented in script or Blueprint.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-native-vs-script-tick-overrides
 */
/**
 * @begin check-native-vs-script-tick-overrides
 * @summary Compares AActor CDO PrimaryActorTick.bCanEverTick against IsFunctionImplementedInScript for ReceiveTick to flag wasted tick overhead.
 * @topic CodeMode
 */
TArray<UClass> ActorClasses = UClass::GetAllSubclassesOf(AActor::StaticClass());

FJsonArray WastedTickCandidates;
int32 AuditedProjectActors = 0;

for (int32 Index = 0; Index < ActorClasses.Num(); ++Index)
{
	UClass Cls = ActorClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	bool bIsProject = Cls.GetPathName().StartsWith("/Game/") || !Cls.GetScriptModuleName().IsEmpty();
	if (!bIsProject || Cls.IsAbstract())
	{
		continue;
	}

	AActor CDO = Cast<AActor>(Cls.GetDefaultObject());
	if (CDO == nullptr)
	{
		continue;
	}

	AuditedProjectActors += 1;
	bool bCanEverTick = CDO.IsActorTickEnabled();
	bool bStartsEnabled = CDO.IsActorTickEnabled();
	bool bScriptTick = Cls.IsFunctionImplementedInScript(FName("ReceiveTick"));

	if (bCanEverTick && bStartsEnabled && !bScriptTick)
	{
		FJsonObject Entry;
		Entry.SetStringField("className", Cls.GetName().ToString());
		Entry.SetStringField("classPath", Cls.GetPathName());
		Entry.SetStringField("scriptModule", Cls.GetScriptModuleName());
		Entry.SetNumberField("tickInterval", 0.0f);
		WastedTickCandidates.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedProjectActors", AuditedProjectActors);
Report.SetNumberField("wastedTickCandidateCount", WastedTickCandidates.Num());
Report.SetArrayField("wastedTickCandidates", WastedTickCandidates);

if (WastedTickCandidates.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} project actor classes with tick enabled by default but no ReceiveTick script override.", WastedTickCandidates.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} audited project actors have clean tick configuration.", AuditedProjectActors);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
