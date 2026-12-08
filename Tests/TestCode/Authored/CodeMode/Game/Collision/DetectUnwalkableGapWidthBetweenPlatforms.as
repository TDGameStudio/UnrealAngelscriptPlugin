/**
 * @version v1
 * @summary Measures unwalkable gap widths ahead of platform edge markers using downward traces to verify jump reachability.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-unwalkable-gap-width-between-platforms
 */
/**
 * @begin detect-unwalkable-gap-width-between-platforms
 * @summary Casts sequential downward traces forward from PlatformEdge markers to measure gap span and flag jumps exceeding max jump distance.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for platform gap width audit.");
}

TArray<AActor> Edges;
GetAllActorsOfClassWithTag(FName("PlatformEdge"), Edges);

const float64 MaxJumpDistanceCm = 380.0;
const float64 ProbeIntervalCm = 25.0;
const int32 MaxProbes = 24;
int32 ExceedingGaps = 0;
int32 UnboundedDrops = 0;
FJsonArray GapFindings;

for (int32 Index = 0; Index < Edges.Num(); ++Index)
{
	AActor Edge = Edges[Index];
	if (Edge == nullptr)
	{
		continue;
	}

	FVector StartBase = Edge.GetActorLocation();
	FVector Forward = Edge.GetActorRotation().Vector().GetSafeNormal();
	float64 MeasuredGap = 0.0;
	bool bFoundLanding = false;

	for (int32 Step = 1; Step <= MaxProbes; ++Step)
	{
		float64 Dist = float64(Step) * ProbeIntervalCm;
		FVector ProbeXY = StartBase + Forward * Dist;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Edge);

		FHitResult Hit;
		bool bHit = World.LineTraceSingleByChannel(
			Hit,
			ProbeXY + FVector(0.0, 0.0, 80.0),
			ProbeXY - FVector(0.0, 0.0, 120.0),
			ECollisionChannel::ECC_WorldStatic,
			Params
		);

		if (bHit)
		{
			MeasuredGap = Dist;
			bFoundLanding = true;
			break;
		}
	}

	if (!bFoundLanding)
	{
		UnboundedDrops += 1;
		FJsonObject Item;
		Item.SetStringField("edge", Edge.GetActorNameOrLabel());
		Item.SetStringField("status", "NoLandingWithin600Cm");
		GapFindings.AddObject(Item);
	}
	else if (MeasuredGap > MaxJumpDistanceCm)
	{
		ExceedingGaps += 1;
		FJsonObject Item;
		Item.SetStringField("edge", Edge.GetActorNameOrLabel());
		Item.SetStringField("status", "ExceedsMaxJump");
		Item.SetNumberField("gapWidthCm", MeasuredGap);
		GapFindings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("platformEdgesAudited", Edges.Num());
Report.SetNumberField("exceedingGaps", ExceedingGaps);
Report.SetNumberField("unboundedDrops", UnboundedDrops);
Report.SetArrayField("gapFindings", GapFindings);

UE_LOGFMT(LogAngelscript, Log, "Platform gap audit checked {} edges: {} too wide, {} unbounded.", Edges.Num(), ExceedingGaps, UnboundedDrops);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
