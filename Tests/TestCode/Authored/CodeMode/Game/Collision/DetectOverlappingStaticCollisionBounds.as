/**
 * @version v1
 * @summary Detects deeply interpenetrating static mesh actors using shrunken bounding-box overlap queries to reduce physics solver waste.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-overlapping-static-collision-bounds
 */
/**
 * @begin detect-overlapping-static-collision-bounds
 * @summary Runs OverlapMultiByChannel with inset bounding boxes for StaticMeshActor instances to flag heavily overlapping static colliders.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for static collision bounds overlap audit.");
}

TArray<AStaticMeshActor> StaticActors;
GetAllActorsOfClass(StaticActors);

const float64 ShrinkFactor = 0.85;
int32 ActorsWithOverlaps = 0;
int32 TotalOverlapPairs = 0;
FJsonArray OverlapList;

for (int32 Index = 0; Index < StaticActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = StaticActors[Index];
	if (MeshActor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	MeshActor.GetComponentsByClass(Prims);
	if (Prims.Num() == 0 || Prims[0] == nullptr)
	{
		continue;
	}

	UPrimitiveComponent Prim = Prims[0];
	if (Prim.GetCollisionEnabled() == ECollisionEnabled::NoCollision)
	{
		continue;
	}

	FVector Extent = Prim.GetBoundsExtent() * ShrinkFactor;
	if (Extent.X < 2.0 || Extent.Y < 2.0 || Extent.Z < 2.0)
	{
		continue;
	}

	FCollisionShape InsetBox = FCollisionShape::MakeBox(Extent);
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(MeshActor);

	TArray<FOverlapResult> Overlaps;
	World.OverlapMultiByChannel(
		Overlaps,
		Prim.GetBoundsOrigin(),
		FQuat::Identity,
		ECollisionChannel::ECC_WorldStatic,
		InsetBox,
		Params
	);

	if (Overlaps.Num() > 0)
	{
		ActorsWithOverlaps += 1;
		TotalOverlapPairs += Overlaps.Num();
		FJsonObject Item;
		Item.SetStringField("actor", MeshActor.GetActorNameOrLabel());
		Item.SetNumberField("overlappingStaticCount", Overlaps.Num());
		OverlapList.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("staticMeshesScanned", StaticActors.Num());
Report.SetNumberField("actorsWithDeepOverlaps", ActorsWithOverlaps);
Report.SetNumberField("totalOverlapEntries", TotalOverlapPairs);
Report.SetArrayField("overlaps", OverlapList);

UE_LOGFMT(LogAngelscript, Log, "Static collision bounds audit checked {} actors: {} have deep overlaps.", StaticActors.Num(), ActorsWithOverlaps);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
