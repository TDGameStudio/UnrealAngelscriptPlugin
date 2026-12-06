/**
 * @version v1
 * @summary Detects AActor subclasses whose CDO enables PrimaryActorTick even though ReceiveTick is not implemented in script or Blueprint.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:BPGraph
 *
 * audit-native-vs-script-tick-overrides
 */
/**
 * @begin audit-native-vs-script-tick-overrides
 * @summary Compares AActor CDO PrimaryActorTick.bCanEverTick against IsFunctionImplementedInScript for ReceiveTick to flag wasted tick overhead.
 * @topic CodeMode
 */
TArray<UClass> ActorClasses;
UClass::GetAllSubclassesOf(AActor::StaticClass(), ActorClasses);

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
	if (!bIsProject || Cls.HasAnyClassFlags(CLASS_Abstract))
	{
		continue;
	}

	AActor CDO = Cast<AActor>(Cls.GetDefaultObject(false));
	if (CDO == nullptr)
	{
		continue;
	}

	AuditedProjectActors += 1;
	bool bCanEverTick = CDO.PrimaryActorTick.bCanEverTick;
	bool bStartsEnabled = CDO.PrimaryActorTick.bStartWithTickEnabled;
	bool bScriptTick = Cls.IsFunctionImplementedInScript(n"ReceiveTick");

	if (bCanEverTick && bStartsEnabled && !bScriptTick)
	{
		FJsonObject Entry;
		Entry.SetStringField("className", Cls.GetName());
		Entry.SetStringField("classPath", Cls.GetPathName());
		Entry.SetStringField("scriptModule", Cls.GetScriptModuleName());
		Entry.SetNumberField("tickInterval", CDO.PrimaryActorTick.TickInterval);
		WastedTickCandidates.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedProjectActors", AuditedProjectActors);
Report.SetNumberField("wastedTickCandidateCount", WastedTickCandidates.Num());
Report.SetArrayField("wastedTickCandidates", WastedTickCandidates);

if (WastedTickCandidates.Num() > 0)
{
	Warning(f"Found {WastedTickCandidates.Num()} project actor classes with tick enabled by default but no ReceiveTick script override.");
}
else
{
	Log(f"All {AuditedProjectActors} audited project actors have clean tick configuration.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
