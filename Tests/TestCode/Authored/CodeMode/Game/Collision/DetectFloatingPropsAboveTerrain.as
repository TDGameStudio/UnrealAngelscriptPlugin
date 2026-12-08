/**
 * @version v1
 * @summary Detects ground-bound props floating above terrain or floor geometry beyond a visual gap tolerance.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-floating-props-above-terrain
 */
/**
 * @begin detect-floating-props-above-terrain
 * @summary Casts downward line traces from the bottom bounds of GroundProp tagged actors to quantify floating air gaps.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for floating prop detection.");
}

TArray<AActor> GroundProps;
GetAllActorsOfClassWithTag(FName("GroundProp"), GroundProps);

const float64 MaxAirGapCm = 3.0;
const float64 TraceDepthCm = 1500.0;
int32 FloatingCount = 0;
float64 MaxObservedGap = 0.0;
FJsonArray FloatingProps;

for (int32 Index = 0; Index < GroundProps.Num(); ++Index)
{
	AActor Prop = GroundProps[Index];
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
	FVector BottomPoint = FVector(Origin.X, Origin.Y, Origin.Z - Extent.Z);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Prop);

	FHitResult Hit;
	bool bHit = World.LineTraceSingleByChannel(
		Hit,
		BottomPoint + FVector(0.0, 0.0, 2.0),
		BottomPoint - FVector(0.0, 0.0, TraceDepthCm),
		ECollisionChannel::ECC_WorldStatic,
		Params
	);

	if (bHit)
	{
		float64 Gap = BottomPoint.Z - Hit.ImpactPoint.Z;
		if (Gap > MaxAirGapCm)
		{
			FloatingCount += 1;
			if (Gap > MaxObservedGap)
			{
				MaxObservedGap = Gap;
			}
			FJsonObject Item;
			Item.SetStringField("prop", Prop.GetActorNameOrLabel());
			Item.SetNumberField("airGapCm", Gap);
			Item.SetStringField("groundActor", Hit.GetActor() != nullptr ? Hit.GetActor().GetActorNameOrLabel() : "Unknown");
			FloatingProps.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("propsAudited", GroundProps.Num());
Report.SetNumberField("floatingCount", FloatingCount);
Report.SetNumberField("maxAirGapCm", MaxObservedGap);
Report.SetArrayField("floatingProps", FloatingProps);

UE_LOGFMT(LogAngelscript, Log, "Floating prop audit checked {} props: {} floating (max gap {} cm).", GroundProps.Num(), FloatingCount, MaxObservedGap);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
