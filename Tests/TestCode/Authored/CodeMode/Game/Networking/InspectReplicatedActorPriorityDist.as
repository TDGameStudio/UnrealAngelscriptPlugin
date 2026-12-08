/**
 * @version v1
 * @summary Audit NetPriority values across replicated actors to spot non-critical actors starving player replication bandwidth.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-replicated-actor-priority-dist
 */
/**
 * @begin inspect-replicated-actor-priority-dist
 * @summary Inspect NetPriority across all replicated actors and flag non-player actors configured above the player baseline.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for NetPriority distribution audit.");
}

const float32 HighPriorityCutoff = 3.0f;
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ReplicatedCount = 0;
float32 MaxPrioritySeen = 0.0f;
float32 PrioritySum = 0.0f;
FJsonArray ElevatedNonPlayerActors;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetRemoteRole() == ENetRole::ROLE_None)
	{
		continue;
	}

	ReplicatedCount += 1;
	float32 Priority = Actor.NetPriority;
	PrioritySum += Priority;
	if (Priority > MaxPrioritySeen)
	{
		MaxPrioritySeen = Priority;
	}

	bool bIsCorePlayerActor = (Cast<APawn>(Actor) != nullptr || Cast<APlayerController>(Actor) != nullptr || Cast<APlayerState>(Actor) != nullptr || Cast<AGameStateBase>(Actor) != nullptr);
	if (!bIsCorePlayerActor && Priority >= HighPriorityCutoff)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName().ToString());
		Item.SetNumberField("netPriority", Priority);
		Item.SetNumberField("netUpdateFrequency", Actor.GetNetUpdateFrequency());
		ElevatedNonPlayerActors.AddObject(Item);
	}
}

float32 AveragePriority = ReplicatedCount > 0 ? (PrioritySum / float32(ReplicatedCount)) : 0.0f;

FJsonObject Report;
Report.SetNumberField("replicatedActors", ReplicatedCount);
Report.SetNumberField("averagePriority", AveragePriority);
Report.SetNumberField("maxPriority", MaxPrioritySeen);
Report.SetNumberField("elevatedNonPlayerCount", ElevatedNonPlayerActors.Num());
Report.SetArrayField("elevatedNonPlayerActors", ElevatedNonPlayerActors);

UE_LOGFMT(LogAngelscript, Log, "NetPriority audit: {} replicated actors, avg={}, max={}, elevated non-player={}.", ReplicatedCount, AveragePriority, MaxPrioritySeen, ElevatedNonPlayerActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
