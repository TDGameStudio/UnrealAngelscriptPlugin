/**
 * @version v1
 * @summary Measures water depth beneath tagged water surface probes using multi-traces to identify shallow swimming zones.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-water-surface-depth-probes
 */
/**
 * @begin inspect-water-surface-depth-probes
 * @summary Casts downward LineTraceMultiByChannel rays from WaterProbe actors to measure distance from surface to seabed geometry.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for water depth probe audit.");
}

TArray<AActor> WaterProbes;
GetAllActorsOfClassWithTag(FName("WaterProbe"), WaterProbes);

const float64 MinSwimDepthCm = 140.0;
const float64 MaxProbeDepthCm = 3000.0;
int32 ShallowZoneCount = 0;
int32 BottomlessCount = 0;
FJsonArray DepthSamples;

for (int32 Index = 0; Index < WaterProbes.Num(); ++Index)
{
	AActor Probe = WaterProbes[Index];
	if (Probe == nullptr)
	{
		continue;
	}

	FVector SurfacePos = Probe.GetActorLocation();
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Probe);

	TArray<FHitResult> Hits;
	bool bAnyHit = World.LineTraceMultiByChannel(
		Hits,
		SurfacePos + FVector(0.0, 0.0, 5.0),
		SurfacePos - FVector(0.0, 0.0, MaxProbeDepthCm),
		ECollisionChannel::ECC_WorldStatic,
		Params
	);

	if (!bAnyHit || Hits.Num() == 0)
	{
		BottomlessCount += 1;
		continue;
	}

	float64 SeabedDepth = SurfacePos.Z - Hits[Hits.Num() - 1].ImpactPoint.Z;
	bool bTooShallow = SeabedDepth < MinSwimDepthCm;
	if (bTooShallow)
	{
		ShallowZoneCount += 1;
	}

	FJsonObject Sample;
	Sample.SetStringField("probe", Probe.GetActorNameOrLabel());
	Sample.SetNumberField("depthCm", SeabedDepth);
	Sample.SetNumberField("layersHit", Hits.Num());
	Sample.SetBoolField("belowSwimDepth", bTooShallow);
	DepthSamples.AddObject(Sample);
}

FJsonObject Report;
Report.SetNumberField("probesAudited", WaterProbes.Num());
Report.SetNumberField("shallowZones", ShallowZoneCount);
Report.SetNumberField("bottomlessProbes", BottomlessCount);
Report.SetArrayField("depthSamples", DepthSamples);

UE_LOGFMT(LogAngelscript, Log, "Water depth audit checked {} probes: {} shallow, {} bottomless.", WaterProbes.Num(), ShallowZoneCount, BottomlessCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
