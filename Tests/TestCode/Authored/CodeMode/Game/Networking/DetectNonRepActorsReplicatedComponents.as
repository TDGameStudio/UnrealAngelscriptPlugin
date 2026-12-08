/**
 * @version v1
 * @summary Detect non-replicated actors that own replicated components whose properties and RPCs will never replicate.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-non-rep-actors-replicated-components
 */
/**
 * @begin detect-non-rep-actors-replicated-components
 * @summary Scan actors with bReplicates disabled to find child UActorComponents that have component replication enabled.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for broken component replication audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 BrokenActorCount = 0;
int32 StrandedComponentCount = 0;
FJsonArray BrokenActors;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetRemoteRole() != ENetRole::ROLE_None)
	{
		continue;
	}

	TArray<UActorComponent> Components;
	Actor.GetComponentsByClass(Components);

	FJsonArray StrandedNames;
	for (int32 CompIdx = 0; CompIdx < Components.Num(); ++CompIdx)
	{
		UActorComponent Comp = Components[CompIdx];
		if (Comp != nullptr && Comp.ComponentHasTag(FName("Replicated")))
		{
			StrandedNames.AddString(Comp.GetName().ToString());
			StrandedComponentCount += 1;
		}
	}

	if (StrandedNames.Num() > 0)
	{
		BrokenActorCount += 1;
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName().ToString());
		Item.SetArrayField("strandedComponents", StrandedNames);
		BrokenActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("brokenActorCount", BrokenActorCount);
Report.SetNumberField("strandedComponentCount", StrandedComponentCount);
Report.SetArrayField("brokenActors", BrokenActors);

if (BrokenActorCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} non-replicated actors hosting {} stranded replicated components.", BrokenActorCount, StrandedComponentCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No non-replicated actors with stranded replicated components detected.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
