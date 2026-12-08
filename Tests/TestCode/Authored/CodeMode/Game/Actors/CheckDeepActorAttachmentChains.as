/**
 * @version v1
 * @summary Walks actor attachment hierarchies to flag overly deep attachment chains that cause cascading transform update overhead.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-deep-actor-attachment-chains
 */
/**
 * @begin check-deep-actor-attachment-chains
 * @summary Traces GetAttachParentActor links for every attached actor, measuring maximum chain depth and reporting chains exceeding the depth limit.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for attachment chain depth audit.");
}

const int32 MaxRecommendedDepth = 4;
const int32 CycleGuardLimit = 32;

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 AttachedActorCount = 0;
int32 MaxObservedDepth = 0;
FJsonArray DeepChains;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Leaf = Actors[Idx];
	if (Leaf == nullptr)
	{
		continue;
	}

	AActor Parent = Leaf.GetAttachParentActor();
	if (Parent == nullptr)
	{
		continue;
	}

	AttachedActorCount += 1;
	int32 Depth = 0;
	AActor Cursor = Leaf;
	FString ChainPath = Leaf.GetActorNameOrLabel();

	while (Cursor != nullptr && Depth < CycleGuardLimit)
	{
		AActor NextParent = Cursor.GetAttachParentActor();
		if (NextParent == nullptr)
		{
			break;
		}
		Depth += 1;
		ChainPath = FString::Format("{} -> {}", NextParent.GetActorNameOrLabel(), ChainPath);
		Cursor = NextParent;
	}

	if (Depth > MaxObservedDepth)
	{
		MaxObservedDepth = Depth;
	}

	if (Depth >= MaxRecommendedDepth)
	{
		FJsonObject ChainObj;
		ChainObj.SetStringField("leafActor", Leaf.GetActorNameOrLabel());
		ChainObj.SetStringField("rootActor", Cursor != nullptr ? Cursor.GetActorNameOrLabel() : "");
		ChainObj.SetNumberField("depth", Depth);
		ChainObj.SetStringField("chainPath", ChainPath);
		DeepChains.AddObject(ChainObj);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("attachedActorCount", AttachedActorCount);
Report.SetNumberField("maxObservedDepth", MaxObservedDepth);
Report.SetNumberField("thresholdDepth", MaxRecommendedDepth);
Report.SetArrayField("deepChains", DeepChains);

UE_LOGFMT(LogAngelscript, Log, "Attachment depth audit: {} attached actors, max depth {}, {} deep chains.", AttachedActorCount, MaxObservedDepth, DeepChains.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
