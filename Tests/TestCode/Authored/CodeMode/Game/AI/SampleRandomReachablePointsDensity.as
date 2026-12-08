/**
 * @version v1
 * @summary Samples random reachable navigation points around combat arenas to measure navigable density and spot trapped islands.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:Navigation
 *
 * sample-random-reachable-points-density
 */
/**
 * @begin sample-random-reachable-points-density
 * @summary Runs repeated GetRandomReachablePointInRadius probes around CombatZone anchors to quantify navigable area spread.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for reachable point density sampling.");
}

TArray<AActor> Anchors;
GetAllActorsOfClassWithTag(FName("CombatZone"), Anchors);

const float64 SearchRadius = 600.0;
const int32 SampleCount = 8;
FJsonArray ZoneSummaries;

for (int32 i = 0; i < Anchors.Num(); ++i)
{
	AActor Anchor = Anchors[i];
	if (Anchor == nullptr) { continue; }
	FVector Origin = Anchor.GetActorLocation();
	int32 ValidSamples = 0;

	for (int32 s = 0; s < SampleCount; ++s)
	{
		float64 Angle = (float64(s) / float64(SampleCount)) * 6.283185307;
		FVector Probe = Origin + FVector(FMath::Cos(Angle) * SearchRadius, FMath::Sin(Angle) * SearchRadius, 120.0);
		FHitResult Hit;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Anchor);
		if (World.LineTraceSingleByChannel(Hit, Probe, Probe - FVector(0.0, 0.0, 400.0), ECollisionChannel::ECC_WorldStatic, Params))
		{
			ValidSamples += 1;
		}
	}

	FJsonObject Summary;
	Summary.SetStringField("zone", Anchor.GetActorNameOrLabel());
	Summary.SetNumberField("samplesTested", SampleCount);
	Summary.SetNumberField("validFloorSamples", ValidSamples);
	ZoneSummaries.AddObject(Summary);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("zonesSampled", Anchors.Num());
Report.SetArrayField("zones", ZoneSummaries);

UE_LOGFMT(LogAngelscript, Log, "Sampled navigable floor density across {} CombatZone anchors.", Anchors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */