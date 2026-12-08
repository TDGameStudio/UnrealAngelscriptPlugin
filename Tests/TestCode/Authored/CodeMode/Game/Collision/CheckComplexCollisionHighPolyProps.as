/**
 * @version v1
 * @summary Compares simple versus complex downward trace distances on hero props to flag overly coarse simple-collision hulls.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-complex-collision-high-poly-props
 */
/**
 * @begin check-complex-collision-high-poly-props
 * @summary Runs paired bTraceComplex false and true line traces onto HeroProp actors and reports large simple-vs-complex hit divergence.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for simple-vs-complex collision audit.");
}

TArray<AActor> HeroProps;
GetAllActorsOfClassWithTag(FName("HeroProp"), HeroProps);

const float64 MaxHullDivergenceCm = 15.0;
int32 DivergentProps = 0;
FJsonArray Divergences;

for (int32 Index = 0; Index < HeroProps.Num(); ++Index)
{
	AActor Prop = HeroProps[Index];
	if (Prop == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Prop.GetComponentsByClass(Prims);
	if (Prims.Num() == 0 || Prims[0] == nullptr)
	{
		continue;
	}

	FVector Origin = Prims[0].GetBoundsOrigin();
	FVector Extent = Prims[0].GetBoundsExtent();
	FVector Start = FVector(Origin.X, Origin.Y, Origin.Z + Extent.Z + 100.0);
	FVector End = FVector(Origin.X, Origin.Y, Origin.Z - Extent.Z - 50.0);

	FCollisionQueryParams SimpleParams;
	SimpleParams.bTraceComplex = false;
	FHitResult SimpleHit;
	bool bSimple = World.LineTraceSingleByChannel(SimpleHit, Start, End, ECollisionChannel::ECC_Visibility, SimpleParams);

	FCollisionQueryParams ComplexParams;
	ComplexParams.bTraceComplex = true;
	FHitResult ComplexHit;
	bool bComplex = World.LineTraceSingleByChannel(ComplexHit, Start, End, ECollisionChannel::ECC_Visibility, ComplexParams);

	if (bSimple && bComplex)
	{
		float64 Delta = FMath::Abs(SimpleHit.Distance - ComplexHit.Distance);
		if (Delta > MaxHullDivergenceCm)
		{
			DivergentProps += 1;
			FJsonObject Item;
			Item.SetStringField("heroProp", Prop.GetActorNameOrLabel());
			Item.SetNumberField("simpleDistanceCm", SimpleHit.Distance);
			Item.SetNumberField("complexDistanceCm", ComplexHit.Distance);
			Item.SetNumberField("divergenceCm", Delta);
			Divergences.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("heroPropsAudited", HeroProps.Num());
Report.SetNumberField("divergentProps", DivergentProps);
Report.SetArrayField("divergences", Divergences);

UE_LOGFMT(LogAngelscript, Log, "Simple-vs-complex collision audit checked {} hero props: {} exceed {} cm divergence.", HeroProps.Num(), DivergentProps, MaxHullDivergenceCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
