/**
 * @version v1
 * @summary Compare replicated actor existence parity between PIE Server and PIE Clients using FNetworkGUID lookups.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * compare-pie-server-client-actor-exist-parity
 */
/**
 * @begin compare-pie-server-client-actor-exist-parity
 * @summary Cross-check Server always-relevant replicated actors against each PIE Client FNetGUIDCache to detect missing or orphaned client actors.
 * @topic CodeMode
 */
TArray<FWorldContext> Contexts = GEngine.GetWorldContexts();
UWorld ServerWorld = nullptr;
TArray<UWorld> ClientWorlds;

for (int32 Index = 0; Index < Contexts.Num(); ++Index)
{
	UWorld Candidate = Contexts[Index].World();
	if (Candidate == nullptr || Candidate.GetWorldType() != EWorldType::PIE)
	{
		continue;
	}

	if (Candidate.GetNetMode() == ENetMode::NM_DedicatedServer || Candidate.GetNetMode() == ENetMode::NM_ListenServer)
	{
		ServerWorld = Candidate;
	}
	else if (Candidate.GetNetMode() == ENetMode::NM_Client)
	{
		ClientWorlds.Add(Candidate);
	}
}

if (ServerWorld == nullptr || ClientWorlds.Num() == 0)
{
	Throw("Requires active PIE Server and PIE Client worlds for actor existence parity check.");
}

UNetDriver ServerDriver = ServerWorld.GetNetDriver();
TArray<AActor> ServerActors;
NetDebug::GetWorldActors(ServerWorld, ServerActors);

int32 MissingOnClientCount = 0;
FJsonArray MissingEntries;

for (int32 ClientIdx = 0; ClientIdx < ClientWorlds.Num(); ++ClientIdx)
{
	UWorld ClientWorld = ClientWorlds[ClientIdx];
	UNetDriver ClientDriver = ClientWorld.GetNetDriver();
	if (ServerDriver == nullptr || ClientDriver == nullptr)
	{
		continue;
	}

	for (int32 ActorIdx = 0; ActorIdx < ServerActors.Num(); ++ActorIdx)
	{
		AActor ServerActor = ServerActors[ActorIdx];
		if (ServerActor == nullptr || !ServerActor.GetIsReplicated() || !ServerActor.bAlwaysRelevant)
		{
			continue;
		}

		uint32 NetGuid = NetDebug::GetObjectNetGuid(ServerDriver, ServerActor);
		if (NetGuid == 0)
		{
			continue;
		}

		UObject ClientMatch = NetDebug::FindObjectByNetGuid(ClientDriver, NetGuid);
		if (ClientMatch == nullptr)
		{
			MissingOnClientCount += 1;
			FJsonObject Item;
			Item.SetStringField("clientWorld", ClientWorld.GetName().ToString());
			Item.SetStringField("serverActor", ServerActor.GetActorNameOrLabel());
			Item.SetStringField("class", ServerActor.GetClass().GetName().ToString());
			Item.SetNumberField("netGuid", NetGuid);
			MissingEntries.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("clientWorldCount", ClientWorlds.Num());
Report.SetNumberField("missingAlwaysRelevantOnClientCount", MissingOnClientCount);
Report.SetArrayField("missingActors", MissingEntries);

UE_LOGFMT(LogAngelscript, Log, "PIE actor existence parity check: {} always-relevant server actors missing on PIE clients.", MissingOnClientCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
