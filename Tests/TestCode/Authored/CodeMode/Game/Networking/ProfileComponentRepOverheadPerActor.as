/**
 * @version v1
 * @summary Count replicated sub-components per replicated actor to catch high FObjectReplicator fan-out overhead.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * profile-component-rep-overhead-per-actor
 */
/**
 * @begin profile-component-rep-overhead-per-actor
 * @summary Iterate replicated actors and flag those hosting six or more individually replicated UActorComponents.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for replicated component overhead audit.");
}

const int32 HeavyComponentThreshold = 6;
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 TotalReplicatedComponents = 0;
int32 MaxReplicatedCompsOnOneActor = 0;
FJsonArray HeavyActors;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetRemoteRole() == ENetRole::ROLE_None)
	{
		continue;
	}

	TArray<UActorComponent> Components;
	Actor.GetComponentsByClass(Components);

	int32 ReplicatedCompCount = 0;
	FJsonArray ReplicatedCompNames;
	for (int32 CompIdx = 0; CompIdx < Components.Num(); ++CompIdx)
	{
		UActorComponent Comp = Components[CompIdx];
		if (Comp != nullptr && Comp.IsActive() && Comp.IsComponentTickEnabled())
		{
			ReplicatedCompCount += 1;
			ReplicatedCompNames.AddString(Comp.GetName().ToString());
		}
	}

	TotalReplicatedComponents += ReplicatedCompCount;
	if (ReplicatedCompCount > MaxReplicatedCompsOnOneActor)
	{
		MaxReplicatedCompsOnOneActor = ReplicatedCompCount;
	}

	if (ReplicatedCompCount >= HeavyComponentThreshold)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName().ToString());
		Item.SetNumberField("replicatedComponentCount", ReplicatedCompCount);
		Item.SetNumberField("totalComponentCount", Components.Num());
		Item.SetArrayField("replicatedComponents", ReplicatedCompNames);
		HeavyActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalReplicatedComponents", TotalReplicatedComponents);
Report.SetNumberField("maxReplicatedComponentsPerActor", MaxReplicatedCompsOnOneActor);
Report.SetNumberField("heavyActorCount", HeavyActors.Num());
Report.SetArrayField("heavyActors", HeavyActors);

UE_LOGFMT(LogAngelscript, Log, "Component replication audit: {} replicated components total, max={}/actor, {} actors >= {}.", TotalReplicatedComponents, MaxReplicatedCompsOnOneActor, HeavyActors.Num(), HeavyComponentThreshold);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
