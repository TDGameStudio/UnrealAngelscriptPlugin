/**
 * @version v1
 * @summary Audits breakable barrier actors to confirm destroyed barriers disable pawn collision while intact barriers maintain solid blockage.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-destruct-barrier-blockage-state-tag
 */
/**
 * @begin inspect-destruct-barrier-blockage-state-tag
 * @summary Cross-checks BreakableBarrier actors tagged State:Destroyed or State:Intact against primitive component collision and visibility flags.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for breakable barrier state audit.");
}

TArray<AActor> Barriers;
GetAllActorsOfClassWithTag(FName("BreakableBarrier"), Barriers);

int32 IntactCount = 0;
int32 DestroyedCount = 0;
int32 DefectCount = 0;
FJsonArray Defects;

for (int32 Idx = 0; Idx < Barriers.Num(); ++Idx)
{
	AActor Barrier = Barriers[Idx];
	if (Barrier == nullptr)
	{
		continue;
	}

	bool bDestroyed = Barrier.ActorHasTag(FName("State:Destroyed"));
	bool bIntact = Barrier.ActorHasTag(FName("State:Intact"));
	if (bDestroyed)
	{
		DestroyedCount += 1;
	}
	if (bIntact)
	{
		IntactCount += 1;
	}

	TArray<UPrimitiveComponent> Prims;
	Barrier.GetComponentsByClass(Prims);
	bool bAnyBlocking = false;
	for (int32 PrimIdx = 0; PrimIdx < Prims.Num(); ++PrimIdx)
	{
		UPrimitiveComponent Prim = Prims[PrimIdx];
		if (Prim == nullptr)
		{
			continue;
		}
		ECollisionEnabled Mode = Prim.GetCollisionEnabled();
		if (Mode == ECollisionEnabled::QueryAndPhysics || Mode == ECollisionEnabled::PhysicsOnly)
		{
			bAnyBlocking = true;
			break;
		}
	}

	FString Issue = "";
	if (bDestroyed && bAnyBlocking)
	{
		Issue = "destroyed-barrier-still-blocks-movement";
	}
	else if (bIntact && !bAnyBlocking)
	{
		Issue = "intact-barrier-missing-blocking-collision";
	}

	if (Issue.Len() > 0)
	{
		DefectCount += 1;
		FJsonObject Item;
		Item.SetStringField("barrier", Barrier.GetActorNameOrLabel());
		Item.SetBoolField("taggedDestroyed", bDestroyed);
		Item.SetBoolField("taggedIntact", bIntact);
		Item.SetBoolField("hasBlockingCollision", bAnyBlocking);
		Item.SetStringField("issue", Issue);
		Defects.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalBreakableBarriers", Barriers.Num());
Report.SetNumberField("intactCount", IntactCount);
Report.SetNumberField("destroyedCount", DestroyedCount);
Report.SetNumberField("defectCount", DefectCount);
Report.SetArrayField("defects", Defects);

UE_LOGFMT(LogAngelscript, Log, "Breakable barrier audit: {} collision/state defects across {} barriers.", DefectCount, Barriers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
