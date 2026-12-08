/**
 * @version v1
 * @summary Audits actor Owner chains and Instigator references across the world to surface deep ownership hierarchies and replication roots.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-actor-owner-instigator-chain
 */
/**
 * @begin inspect-actor-owner-instigator-chain
 * @summary Walks GetOwner chains for every actor in the current world, records Instigator assignments, and reports maximum ownership chain depth.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 OwnedActorCount = 0;
int32 InstigatorAssignedCount = 0;
int32 MaxOwnerChainDepth = 0;
FJsonArray OwnedEntries;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	AActor DirectOwner = Actor.GetOwner();
	APawn Instigator = Actor.GetInstigator();
	if (Instigator != nullptr)
	{
		InstigatorAssignedCount += 1;
	}

	if (DirectOwner == nullptr)
	{
		continue;
	}

	OwnedActorCount += 1;
	int32 ChainDepth = 0;
	AActor Cursor = DirectOwner;
	AActor TopOwner = DirectOwner;

	while (Cursor != nullptr && ChainDepth < 32)
	{
		ChainDepth += 1;
		TopOwner = Cursor;
		Cursor = Cursor.GetOwner();
	}

	if (ChainDepth > MaxOwnerChainDepth)
	{
		MaxOwnerChainDepth = ChainDepth;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetStringField("directOwner", DirectOwner.GetActorNameOrLabel());
	Entry.SetStringField("topOwner", TopOwner.GetActorNameOrLabel());
	Entry.SetNumberField("chainDepth", ChainDepth);
	Entry.SetStringField("instigator", Instigator != nullptr ? Instigator.GetActorNameOrLabel() : "None");
	OwnedEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("ownedActorCount", OwnedActorCount);
Report.SetNumberField("instigatorAssignedCount", InstigatorAssignedCount);
Report.SetNumberField("maxOwnerChainDepth", MaxOwnerChainDepth);
Report.SetArrayField("ownedActors", OwnedEntries);

UE_LOGFMT(LogAngelscript, Log, "Ownership audit: {} owned actors, {} with instigator, max chain depth {}.", OwnedActorCount, InstigatorAssignedCount, MaxOwnerChainDepth);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
