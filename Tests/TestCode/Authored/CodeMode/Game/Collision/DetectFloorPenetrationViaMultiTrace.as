/**
 * @version v1
 * @summary Detects static props whose bounding bottoms penetrate below supporting floor surfaces using multi-hit vertical traces.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-floor-penetration-via-multi-trace
 */
/**
 * @begin detect-floor-penetration-via-multi-trace
 * @summary Casts downward multi-traces through Prop tagged actors and compares their lowest bound Z against the supporting floor hit Z.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for floor penetration audit.");
}

TArray<AActor> Props;
GetAllActorsOfClassWithTag(FName("Prop"), Props);

const float64 PenetrationTolerance = 5.0;
int32 PenetratingCount = 0;
int32 UnsupportedCount = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < Props.Num(); ++Index)
{
	AActor Prop = Props[Index];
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

	FVector BoundsOrigin = Prims[0].GetBoundsOrigin();
	FVector BoundsExtent = Prims[0].GetBoundsExtent();
	float64 PropBottomZ = BoundsOrigin.Z - BoundsExtent.Z;

	FVector Start = FVector(BoundsOrigin.X, BoundsOrigin.Y, BoundsOrigin.Z + BoundsExtent.Z + 50.0);
	FVector End = FVector(BoundsOrigin.X, BoundsOrigin.Y, PropBottomZ - 300.0);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Prop);

	TArray<FHitResult> Hits;
	bool bAnyHit = World.LineTraceMultiByChannel(
		Hits,
		Start,
		End,
		ECollisionChannel::ECC_WorldStatic,
		Params
	);

	if (!bAnyHit || Hits.Num() == 0)
	{
		UnsupportedCount += 1;
		continue;
	}

	float64 FloorZ = Hits[0].ImpactPoint.Z;
	float64 SinkDepth = FloorZ - PropBottomZ;
	if (SinkDepth > PenetrationTolerance)
	{
		PenetratingCount += 1;
		FJsonObject Item;
		Item.SetStringField("prop", Prop.GetActorNameOrLabel());
		Item.SetNumberField("sinkDepthCm", SinkDepth);
		Item.SetNumberField("propBottomZ", PropBottomZ);
		Item.SetNumberField("floorZ", FloorZ);
		Item.SetStringField("floorActor", Hits[0].GetActor() != nullptr ? Hits[0].GetActor().GetActorNameOrLabel() : "Unknown");
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("propsAudited", Props.Num());
Report.SetNumberField("penetratingProps", PenetratingCount);
Report.SetNumberField("unsupportedProps", UnsupportedCount);
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Floor penetration audit checked {} props: {} sunk into floor, {} unsupported.", Props.Num(), PenetratingCount, UnsupportedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
