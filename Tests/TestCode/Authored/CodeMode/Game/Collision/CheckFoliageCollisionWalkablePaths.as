/**
 * @version v1
 * @summary Queries sphere overlaps along walkable path nodes to flag foliage or small decorative props with blocking collision.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-foliage-collision-walkable-paths
 */
/**
 * @begin check-foliage-collision-walkable-paths
 * @summary Runs OverlapMultiByChannel around PathNode actors and flags small blocking primitives encroaching on pedestrian walkways.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for path foliage collision audit.");
}

TArray<AActor> PathNodes;
GetAllActorsOfClassWithTag(FName("PathNode"), PathNodes);

const float32 PathClearRadius = 120.0f;
const float64 SmallPropMaxRadius = 85.0;
FCollisionShape PathSphere = FCollisionShape::MakeSphere(PathClearRadius);

int32 Encroachments = 0;
FJsonArray EncroachingItems;

for (int32 Index = 0; Index < PathNodes.Num(); ++Index)
{
	AActor Node = PathNodes[Index];
	if (Node == nullptr)
	{
		continue;
	}

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Node);

	TArray<FOverlapResult> Overlaps;
	World.OverlapMultiByChannel(
		Overlaps,
		Node.GetActorLocation() + FVector(0.0, 0.0, 60.0),
		FQuat::Identity,
		ECollisionChannel::ECC_Pawn,
		PathSphere,
		Params
	);

	for (int32 O = 0; O < Overlaps.Num(); ++O)
	{
		UPrimitiveComponent Comp = Overlaps[O].GetComponent();
		AActor HitActor = Overlaps[O].GetActor();
		if (Comp == nullptr || HitActor == nullptr)
		{
			continue;
		}

		FName Profile = Comp.GetCollisionProfileName();
		bool bBlocksMovement = (Profile == FName("BlockAll") || Profile == FName("BlockAllDynamic"));
		if (bBlocksMovement && Comp.GetBoundsRadius() <= SmallPropMaxRadius)
		{
			Encroachments += 1;
			FJsonObject Item;
			Item.SetStringField("pathNode", Node.GetActorNameOrLabel());
			Item.SetStringField("actor", HitActor.GetActorNameOrLabel());
			Item.SetStringField("component", Comp.GetName().ToString());
			Item.SetNumberField("boundsRadius", Comp.GetBoundsRadius());
			EncroachingItems.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("pathNodesAudited", PathNodes.Num());
Report.SetNumberField("smallBlockingEncroachments", Encroachments);
Report.SetArrayField("encroachments", EncroachingItems);

UE_LOGFMT(LogAngelscript, Log, "Walkable path foliage audit checked {} nodes: {} small blocking encroachments found.", PathNodes.Num(), Encroachments);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
