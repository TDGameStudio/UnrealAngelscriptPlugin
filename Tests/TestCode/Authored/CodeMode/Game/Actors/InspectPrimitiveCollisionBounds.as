/**
 * @version v1
 * @summary Audits UPrimitiveComponents for degenerate zero-radius bounds or redundant overlap-event flags when collision is disabled.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-primitive-collision-bounds
 */
/**
 * @begin inspect-primitive-collision-bounds
 * @summary Scans UPrimitiveComponents across all world actors to catch zero-radius bounds and GenerateOverlapEvents enabled alongside NoCollision.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ScannedPrimitives = 0;
int32 ZeroBoundsCount = 0;
int32 MismatchedOverlapCount = 0;
FJsonArray Findings;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Actor = AllActors[ActorIndex];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);
	for (int32 PrimIndex = 0; PrimIndex < Primitives.Num(); ++PrimIndex)
	{
		UPrimitiveComponent Prim = Primitives[PrimIndex];
		if (Prim == nullptr || Prim.IsVisualizationComponent())
		{
			continue;
		}

		ScannedPrimitives += 1;
		float32 BoundsRadius = Prim.GetBoundsRadius();
		bool bZeroBounds = BoundsRadius <= 0.01;
		bool bNoCollision = (Prim.GetCollisionEnabled() == ECollisionEnabled::NoCollision);
		bool bMismatchedOverlap = bNoCollision && Prim.GetGenerateOverlapEvents();

		if (!bZeroBounds && !bMismatchedOverlap)
		{
			continue;
		}

		if (bZeroBounds)
		{
			ZeroBoundsCount += 1;
		}
		if (bMismatchedOverlap)
		{
			MismatchedOverlapCount += 1;
		}

		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
		Item.SetStringField("collisionProfile", FString::Format("{}", Prim.GetCollisionProfileName()));
		Item.SetNumberField("boundsRadius", BoundsRadius);
		Item.SetBoolField("zeroBounds", bZeroBounds);
		Item.SetBoolField("overlapWithoutCollision", bMismatchedOverlap);
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPrimitives", ScannedPrimitives);
Report.SetNumberField("zeroBoundsCount", ZeroBoundsCount);
Report.SetNumberField("mismatchedOverlapCount", MismatchedOverlapCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} primitive components: {} zero-bounds, {} overlap-without-collision.", ScannedPrimitives, ZeroBoundsCount, MismatchedOverlapCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
