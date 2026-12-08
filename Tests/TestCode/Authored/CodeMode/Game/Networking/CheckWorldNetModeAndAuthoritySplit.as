/**
 * @version v1
 * @summary Audit the current world net mode and classify all actors by authority and network role to flag role anomalies.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-world-net-mode-and-authority-split
 */
/**
 * @begin check-world-net-mode-and-authority-split
 * @summary Classify every actor in the active runtime world by authority and local or remote network role.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for net mode audit.");
}

ENetMode NetMode = World.GetNetMode();
FString NetModeLabel = "Standalone";
if (NetMode == ENetMode::NM_DedicatedServer)
{
	NetModeLabel = "DedicatedServer";
}
else if (NetMode == ENetMode::NM_ListenServer)
{
	NetModeLabel = "ListenServer";
}
else if (NetMode == ENetMode::NM_Client)
{
	NetModeLabel = "Client";
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 AuthorityCount = 0;
int32 AutonomousProxyCount = 0;
int32 SimulatedProxyCount = 0;
int32 RoleNoneCount = 0;
FJsonArray Anomalies;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	ENetRole LocalRole = Actor.GetLocalRole();
	ENetRole RemoteRole = Actor.GetRemoteRole();

	if (Actor.HasAuthority())
	{
		AuthorityCount += 1;
	}

	if (LocalRole == ENetRole::ROLE_AutonomousProxy)
	{
		AutonomousProxyCount += 1;
	}
	else if (LocalRole == ENetRole::ROLE_SimulatedProxy)
	{
		SimulatedProxyCount += 1;
	}
	else if (LocalRole == ENetRole::ROLE_None)
	{
		RoleNoneCount += 1;
	}

	bool bReplicated = (RemoteRole != ENetRole::ROLE_None || LocalRole == ENetRole::ROLE_SimulatedProxy || LocalRole == ENetRole::ROLE_AutonomousProxy);
	if (NetMode == ENetMode::NM_Client && LocalRole == ENetRole::ROLE_Authority && bReplicated)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName().ToString());
		Item.SetStringField("issue", "Replicated actor holds ROLE_Authority on NM_Client");
		Anomalies.AddObject(Item);
	}
	else if ((NetMode == ENetMode::NM_DedicatedServer || NetMode == ENetMode::NM_ListenServer) && bReplicated && RemoteRole == ENetRole::ROLE_None)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName().ToString());
		Item.SetStringField("issue", "Replicated server actor has RemoteRole ROLE_None");
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetStringField("netMode", NetModeLabel);
Report.SetNumberField("totalActors", AllActors.Num());
Report.SetNumberField("authorityCount", AuthorityCount);
Report.SetNumberField("autonomousProxyCount", AutonomousProxyCount);
Report.SetNumberField("simulatedProxyCount", SimulatedProxyCount);
Report.SetNumberField("roleNoneCount", RoleNoneCount);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "NetMode={}: scanned {} actors (Authority={}, Autonomous={}, Simulated={}, Anomalies={}).", NetModeLabel, AllActors.Num(), AuthorityCount, AutonomousProxyCount, SimulatedProxyCount, Anomalies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
