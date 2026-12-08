/**
 * @version v1
 * @summary Audits replicated AActor subclasses to verify whether replication callbacks and server RPCs resolve consistently across AngelScript and Blueprint.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-replication-event-interop-mismatch
 */
/**
 * @begin check-replication-event-interop-mismatch
 * @summary Inspects replicated project AActor CDOs and checks FindFunctionByName for standard replication hooks and script implementation status.
 * @topic CodeMode
 */
TArray<UClass> ActorClasses = UClass::GetAllSubclassesOf(AActor::StaticClass());

FJsonArray ReplicatedActors;
int32 ReplicatedASCount = 0;
int32 ReplicatedBPCount = 0;

for (int32 Index = 0; Index < ActorClasses.Num(); ++Index)
{
	UClass Cls = ActorClasses[Index];
	if (Cls == nullptr || Cls.IsAbstract())
	{
		continue;
	}

	bool bIsProject = Cls.GetPathName().StartsWith("/Game/") || !Cls.GetScriptModuleName().IsEmpty();
	if (!bIsProject)
	{
		continue;
	}

	AActor CDO = Cast<AActor>(Cls.GetDefaultObject());
	if (CDO == nullptr || !CDO.GetIsReplicated())
	{
		continue;
	}

	bool bIsAS = !Cls.GetScriptModuleName().IsEmpty();
	if (bIsAS)
	{
		ReplicatedASCount += 1;
	}
	else
	{
		ReplicatedBPCount += 1;
	}

	bool bHasOnRepOwner = Cls.FindFunctionByName(FName("OnRep_Owner")) != nullptr;
	bool bHasOnRepInstigator = Cls.FindFunctionByName(FName("OnRep_Instigator")) != nullptr;
	bool bHasNetMulticastInit = Cls.FindFunctionByName(FName("Multicast_InitializeState")) != nullptr;

	FJsonObject Entry;
	Entry.SetStringField("className", Cls.GetName().ToString());
	Entry.SetStringField("origin", bIsAS ? "AngelScript" : "Blueprint");
	Entry.SetNumberField("netUpdateFrequency", CDO.GetNetUpdateFrequency());
	Entry.SetNumberField("netCullDistanceSquared", CDO.GetNetCullDistanceSquared());
	Entry.SetBoolField("hasOnRepOwner", bHasOnRepOwner);
	Entry.SetBoolField("hasOnRepInstigator", bHasOnRepInstigator);
	Entry.SetBoolField("hasMulticastInit", bHasNetMulticastInit);
	ReplicatedActors.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("replicatedActorClassCount", ReplicatedActors.Num());
Report.SetNumberField("replicatedAngelScriptCount", ReplicatedASCount);
Report.SetNumberField("replicatedBlueprintCount", ReplicatedBPCount);
Report.SetArrayField("replicatedActors", ReplicatedActors);

UE_LOGFMT(LogAngelscript, Log, "Audited {} replicated project actor classes (AS={}, BP={}).", ReplicatedActors.Num(), ReplicatedASCount, ReplicatedBPCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
