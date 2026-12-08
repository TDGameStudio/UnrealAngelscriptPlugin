/**
 * @version v1
 * @summary Probes ceiling height above tagged walkway markers to identify low-clearance overhead hazards.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-ceiling-height-over-walkways
 */
/**
 * @begin check-ceiling-height-over-walkways
 * @summary Casts upward visibility traces from WalkwayProbe actors and flags overhead ceilings below minimum standing clearance.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for ceiling height probes.");
}

TArray<AActor> Probes;
GetAllActorsOfClassWithTag(FName("WalkwayProbe"), Probes);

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
	bool bHit = World.LineTraceSingleByChannel(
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
		Item.SetStringField("ceilingActor", Hit.GetActor() != nullptr ? Hit.GetActor().GetActorNameOrLabel() : "Unknown");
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
	UE_LOGFMT(LogAngelscript, Warning, "Found {} walkway probes with ceiling clearance below {} cm.", LowCeilingCount, MinHeadClearance);
}
UE_LOGFMT(LogAngelscript, Log, "Audited {} walkway ceiling probes; lowest clearance was {} cm.", Probes.Num(), LowestObservedClearance);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
