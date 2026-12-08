/**
 * @version v1
 * @summary Audit runtime gameplay actors for role and replication mismatches that silently drop networked RPC invocations.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-rpc-called-on-non-authority-actors
 */
/**
 * @begin detect-rpc-called-on-non-authority-actors
 * @summary Scan actors tagged for RPC dispatch against GetIsReplicated, GetLocalRole, and GetRemoteRole to flag non-replicated or simulated-proxy misuse.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for RPC authority role audit.");
}

TArray<AActor> TaggedActors;
GetAllActorsOfClassWithTag(FName("RpcDispatchTarget"), TaggedActors);

if (TaggedActors.Num() == 0)
{
	GetAllActorsOfClass(APawn::StaticClass(), TaggedActors);
}

int32 ValidAuthorityActors = 0;
int32 NonReplicatedMisconfig = 0;
int32 SimulatedProxyMisconfig = 0;
FJsonArray FlaggedActors;

for (int32 Idx = 0; Idx < TaggedActors.Num(); ++Idx)
{
	AActor Actor = TaggedActors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	ENetRole LocalRole = Actor.GetLocalRole();
	ENetRole RemoteRole = Actor.GetRemoteRole();
	bool bReplicated = (RemoteRole != ENetRole::ROLE_None || LocalRole == ENetRole::ROLE_SimulatedProxy || LocalRole == ENetRole::ROLE_AutonomousProxy);

	if (!bReplicated)
	{
		NonReplicatedMisconfig += 1;
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName().ToString());
		Item.SetStringField("issue", "NotReplicated");
		FlaggedActors.AddObject(Item);
	}
	else if (LocalRole == ENetRole::ROLE_SimulatedProxy && RemoteRole == ENetRole::ROLE_Authority)
	{
		SimulatedProxyMisconfig += 1;
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName().ToString());
		Item.SetStringField("issue", "SimulatedProxyCannotSendServerRpc");
		FlaggedActors.AddObject(Item);
	}
	else
	{
		ValidAuthorityActors += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("evaluatedActors", TaggedActors.Num());
Report.SetNumberField("validAuthorityOrAutonomousCount", ValidAuthorityActors);
Report.SetNumberField("nonReplicatedCount", NonReplicatedMisconfig);
Report.SetNumberField("simulatedProxyCount", SimulatedProxyMisconfig);
Report.SetArrayField("flaggedActors", FlaggedActors);

UE_LOGFMT(LogAngelscript, Log, "RPC role readiness: {}/{} valid, {} non-replicated, {} simulated proxies.", ValidAuthorityActors, TaggedActors.Num(), NonReplicatedMisconfig, SimulatedProxyMisconfig);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
