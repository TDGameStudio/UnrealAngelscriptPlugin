/**
 * @version v1
 * @summary Audit replicated actors in the live world for valid authority/role pairings, net update frequency bounds, and sane net cull distances.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:NetworkQA
 *
 * verify-replication-role-and-cull-sanity
 */
/**
 * @begin verify-replication-role-and-cull-sanity
 * @summary Inspects live actors' LocalRole, RemoteRole, NetUpdateFrequency, and NetCullDistanceSquared to catch networking misconfigurations during playtests.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for replication role and cull sanity check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

const float MaxReasonableNetFreq = 120.0f;
int32 ReplicatedCount = 0;
FJsonArray Issues;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor ActorObj = Actors[Idx];
	if (ActorObj == nullptr || !ActorObj.GetIsReplicated())
	{
		continue;
	}

	ReplicatedCount += 1;
	ENetRole LocalRole = ActorObj.GetLocalRole();
	ENetRole RemoteRole = ActorObj.GetRemoteRole();
	float NetFreq = ActorObj.GetNetUpdateFrequency();
	float CullDistSq = ActorObj.GetNetCullDistanceSquared();

	if (NetFreq > MaxReasonableNetFreq || NetFreq <= 0.0f)
	{
		FJsonObject Item;
		Item.SetStringField("actor", ActorObj.GetActorNameOrLabel());
		Item.SetNumberField("netUpdateFrequency", NetFreq);
		Item.SetStringField("issue", "OutOfRangeNetUpdateFrequency");
		Issues.AddObject(Item);
	}

	if (CullDistSq <= 0.0f)
	{
		FJsonObject Item;
		Item.SetStringField("actor", ActorObj.GetActorNameOrLabel());
		Item.SetNumberField("netCullDistanceSquared", CullDistSq);
		Item.SetStringField("issue", "NonPositiveNetCullDistance");
		Issues.AddObject(Item);
	}

	if (LocalRole == ENetRole::ROLE_None && RemoteRole != ENetRole::ROLE_None)
	{
		FJsonObject Item;
		Item.SetStringField("actor", ActorObj.GetActorNameOrLabel());
		Item.SetNumberField("localRole", int32(LocalRole));
		Item.SetNumberField("remoteRole", int32(RemoteRole));
		Item.SetStringField("issue", "InvalidLocalNoneWithActiveRemoteRole");
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("netMode", int32(World.GetNetMode()));
Report.SetNumberField("replicatedActorCount", ReplicatedCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetBoolField("passed", Issues.Num() == 0);
Report.SetArrayField("issues", Issues);

Log(f"Replication sanity check audited {ReplicatedCount} replicated actors ({Issues.Num()} issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
