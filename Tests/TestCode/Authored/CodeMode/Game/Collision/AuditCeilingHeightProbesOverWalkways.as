/**
 * @version v1
 * @summary Probes ceiling height above tagged walkway markers to identify low-clearance overhead hazards.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-ceiling-height-probes-over-walkways
 */
/**
 * @begin audit-ceiling-height-probes-over-walkways
 * @summary Casts upward visibility traces from WalkwayProbe actors and flags overhead ceilings below minimum standing clearance.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for ceiling height probes.");
}

TArray<AActor> Probes;
GetAllActorsOfClassWithTag(n"WalkwayProbe", Probes);

const float64 MinHeadClearance = 220.0;
const float64 MaxProbeHeight = 1200.0;
int32 OpenSkyCount = 0;
int32 LowCeilingCount = 0;
float64 LowestObservedClearance = MaxProbeHeight;
FJsonArray LowClearances;

for (int32 Index = 0; Index < Probes.Num(); ++Index)
{
	AActor Probe = Probes[Index];
	if (Probe == nullptr)
	{
		continue;
	}

	FVector Base = Probe.GetActorLocation() + FVector(0.0, 0.0, 10.0);
	FVector Top = Base + FVector(0.0, 0.0, MaxProbeHeight);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Probe);

	FHitResult Hit;
	bool bHit = System::LineTraceSingleByChannel(
		Hit,
		Base,
		Top,
		ECollisionChannel::ECC_WorldStatic,
		Params
	);

	if (!bHit)
	{
		OpenSkyCount += 1;
		continue;
	}

	float64 Clearance = Hit.Distance + 10.0;
	if (Clearance < LowestObservedClearance)
	{
		LowestObservedClearance = Clearance;
	}

	if (Clearance < MinHeadClearance)
	{
		LowCeilingCount += 1;
		FJsonObject Item;
		Item.SetStringField("probe", Probe.GetActorNameOrLabel());
		Item.SetNumberField("clearanceCm", Clearance);
		Item.SetNumberField("deficitCm", MinHeadClearance - Clearance);
		Item.SetStringField("ceilingActor", Hit.Actor != nullptr ? Hit.Actor.GetActorNameOrLabel() : "Unknown");
		LowClearances.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("probesTested", Probes.Num());
Report.SetNumberField("openSkyProbes", OpenSkyCount);
Report.SetNumberField("lowCeilingCount", LowCeilingCount);
Report.SetNumberField("lowestClearanceCm", LowestObservedClearance);
Report.SetArrayField("lowClearances", LowClearances);

if (LowCeilingCount > 0)
{
	Warning(f"Found {LowCeilingCount} walkway probes with ceiling clearance below {MinHeadClearance} cm.");
}
Log(f"Audited {Probes.Num()} walkway ceiling probes; lowest clearance was {LowestObservedClearance} cm.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
