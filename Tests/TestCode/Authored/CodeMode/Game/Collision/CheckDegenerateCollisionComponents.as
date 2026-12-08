/**
 * @version v1
 * @summary Detects collision-enabled primitive components with near-zero bounds extent or negative scale that break Chaos collision cooking.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-degenerate-collision-components
 */
/**
 * @begin check-degenerate-collision-components
 * @summary Inspects all collision-enabled primitive components for near-zero bounding box axes or negative actor scale factors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for degenerate collision component audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

const float64 MinAxisExtentCm = 0.1;
int32 DegenerateCount = 0;
int32 NegativeScaleCount = 0;
FJsonArray Findings;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FVector ActorScale = Actor.GetActorScale3D();
	bool bHasNegScale = (ActorScale.X < 0.0 || ActorScale.Y < 0.0 || ActorScale.Z < 0.0);

	TArray<UPrimitiveComponent> Prims;
	Actor.GetComponentsByClass(Prims);
	for (int32 C = 0; C < Prims.Num(); ++C)
	{
		UPrimitiveComponent Prim = Prims[C];
		if (Prim == nullptr || Prim.GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			continue;
		}

		FVector Extent = Prim.GetBoundsExtent();
		bool bZeroAxis = (Extent.X < MinAxisExtentCm || Extent.Y < MinAxisExtentCm || Extent.Z < MinAxisExtentCm);
		if (bZeroAxis || bHasNegScale)
		{
			if (bZeroAxis)
			{
				DegenerateCount += 1;
			}
			if (bHasNegScale)
			{
				NegativeScaleCount += 1;
			}

			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Prim.GetName().ToString());
			Item.SetBoolField("zeroExtentAxis", bZeroAxis);
			Item.SetBoolField("negativeScale", bHasNegScale);
			Item.SetNumberField("minExtent", FMath::Min(Extent.X, FMath::Min(Extent.Y, Extent.Z)));
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("actorsScanned", AllActors.Num());
Report.SetNumberField("zeroExtentColliders", DegenerateCount);
Report.SetNumberField("negativeScaleColliders", NegativeScaleCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Degenerate collision audit: {} zero-extent and {} negative-scale colliders.", DegenerateCount, NegativeScaleCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
