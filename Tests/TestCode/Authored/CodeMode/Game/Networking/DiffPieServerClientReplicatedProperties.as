/**
 * @version v1
 * @summary Diff live CPF_Net replicated properties between PIE Server and PIE Client worlds matched via FNetGUIDCache.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * diff-pie-server-client-replicated-properties
 */
/**
 * @begin diff-pie-server-client-replicated-properties
 * @summary Locate PIE Server and PIE Client worlds from GEngine world contexts, pair actors by FNetworkGUID, and report CPF_Net property desyncs.
 * @topic CodeMode
 */
TArray<FWorldContext> WorldContexts = GEngine.GetWorldContexts();
UWorld ServerWorld = nullptr;
TArray<UWorld> ClientWorlds;

for (int32 Index = 0; Index < WorldContexts.Num(); ++Index)
{
	UWorld Candidate = WorldContexts[Index].World();
	if (Candidate == nullptr || Candidate.GetWorldType() != EWorldType::PIE)
	{
		continue;
	}

	ENetMode Mode = Candidate.GetNetMode();
	if (Mode == ENetMode::NM_DedicatedServer || Mode == ENetMode::NM_ListenServer)
	{
		ServerWorld = Candidate;
	}
	else if (Mode == ENetMode::NM_Client)
	{
		ClientWorlds.Add(Candidate);
	}
}

if (ServerWorld == nullptr || ClientWorlds.Num() == 0)
{
	Throw("Requires at least one PIE Server world and one PIE Client world for live property diffing.");
}

UNetDriver ServerDriver = ServerWorld.GetNetDriver();
int32 ComparedPairs = 0;
int32 TotalDesyncs = 0;
FJsonArray DesyncEntries;

for (int32 ClientIdx = 0; ClientIdx < ClientWorlds.Num(); ++ClientIdx)
{
	UWorld ClientWorld = ClientWorlds[ClientIdx];
	UNetDriver ClientDriver = ClientWorld.GetNetDriver();
	if (ServerDriver == nullptr || ClientDriver == nullptr)
	{
		continue;
	}

	TArray<FReplicatedPropertyDiff> Diffs;
	ComparedPairs += NetDebug::DiffReplicatedProperties(ServerWorld, ClientWorld, Diffs);

	for (int32 DiffIdx = 0; DiffIdx < Diffs.Num(); ++DiffIdx)
	{
		FReplicatedPropertyDiff Diff = Diffs[DiffIdx];
		TotalDesyncs += 1;

		FJsonObject Item;
		Item.SetStringField("clientWorld", ClientWorld.GetName().ToString());
		Item.SetNumberField("netGuid", Diff.NetworkGuidValue);
		Item.SetStringField("actor", Diff.ActorName);
		Item.SetStringField("property", Diff.PropertyName);
		Item.SetStringField("serverValue", Diff.ServerValueText);
		Item.SetStringField("clientValue", Diff.ClientValueText);
		DesyncEntries.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("serverWorld", ServerWorld.GetName().ToString());
Report.SetNumberField("clientWorldCount", ClientWorlds.Num());
Report.SetNumberField("comparedActorPairs", ComparedPairs);
Report.SetNumberField("desyncCount", TotalDesyncs);
Report.SetArrayField("desyncs", DesyncEntries);

if (TotalDesyncs > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "PIE Server-vs-Client diff found {} live CPF_Net property desyncs across {} paired actors.", TotalDesyncs, ComparedPairs);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "PIE Server-vs-Client diff clean across {} paired actors and {} clients.", ComparedPairs, ClientWorlds.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
