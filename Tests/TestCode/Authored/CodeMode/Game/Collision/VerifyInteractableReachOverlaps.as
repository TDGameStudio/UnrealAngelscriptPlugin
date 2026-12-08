/**
 * @version v1
 * @summary Verifies interactable actors are reachable from nearby player anchor positions without blocking glass or counter collision.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * verify-interactable-reach-overlaps
 */
/**
 * @begin verify-interactable-reach-overlaps
 * @summary Queries reach-radius overlaps around Interactable actors and verifies unobstructed visibility traces from PlayerAnchor positions.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for interactable reach audit.");
}

TArray<AActor> Interactables;
GetAllActorsOfClassWithTag(FName("Interactable"), Interactables);

TArray<AActor> Anchors;
GetAllActorsOfClassWithTag(FName("PlayerAnchor"), Anchors);

const float32 ReachRadius = 180.0f;
FCollisionShape ReachSphere = FCollisionShape::MakeSphere(ReachRadius);

int32 ReachableCount = 0;
int32 BlockedInteractables = 0;
FJsonArray BlockedList;

for (int32 Index = 0; Index < Interactables.Num(); ++Index)
{
	AActor Item = Interactables[Index];
	if (Item == nullptr)
	{
		continue;
	}

	FVector ItemLoc = Item.GetActorLocation();
	FCollisionQueryParams OverlapParams;
	OverlapParams.AddIgnoredActor(Item);

	TArray<FOverlapResult> Nearby;
	World.OverlapMultiByChannel(
		Nearby,
		ItemLoc,
		FQuat::Identity,
		ECollisionChannel::ECC_Pawn,
		ReachSphere,
		OverlapParams
	);

	bool bAnyAnchorLineClear = false;
	for (int32 AIdx = 0; AIdx < Anchors.Num(); ++AIdx)
	{
		AActor Anchor = Anchors[AIdx];
		if (Anchor == nullptr)
		{
			continue;
		}

		FVector EyePos = Anchor.GetActorLocation() + FVector(0.0, 0.0, 150.0);
		if ((ItemLoc - EyePos).Size() > float64(ReachRadius) * 1.5)
		{
			continue;
		}

		FCollisionQueryParams TraceParams;
		TraceParams.AddIgnoredActor(Anchor);
		FHitResult Hit;
		bool bHit = World.LineTraceSingleByChannel(Hit, EyePos, ItemLoc, ECollisionChannel::ECC_Visibility, TraceParams);
		if (!bHit || Hit.GetActor() == Item)
		{
			bAnyAnchorLineClear = true;
			break;
		}
	}

	if (bAnyAnchorLineClear)
	{
		ReachableCount += 1;
	}
	else
	{
		BlockedInteractables += 1;
		FJsonObject Entry;
		Entry.SetStringField("interactable", Item.GetActorNameOrLabel());
		Entry.SetNumberField("nearbyPawnOverlaps", Nearby.Num());
		BlockedList.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("interactablesAudited", Interactables.Num());
Report.SetNumberField("reachableCount", ReachableCount);
Report.SetNumberField("blockedCount", BlockedInteractables);
Report.SetArrayField("blockedInteractables", BlockedList);

UE_LOGFMT(LogAngelscript, Log, "Interactable reach audit: {} reachable, {} blocked from player anchors.", ReachableCount, BlockedInteractables);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
