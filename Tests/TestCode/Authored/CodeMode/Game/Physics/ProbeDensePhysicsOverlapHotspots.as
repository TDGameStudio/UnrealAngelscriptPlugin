/**
 * @version v1
 * @summary Probes around awake simulating rigid bodies to locate dense spatial pileup hotspots that spike narrowphase contact generation.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * probe-dense-physics-overlap-hotspots
 */
/**
 * @begin probe-dense-physics-overlap-hotspots
 * @summary Runs sphere overlap queries around awake simulating primitives to detect clusters exceeding 16 dynamic bodies within a 150 cm radius.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for physics pileup hotspot probing.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

float64 ProbeRadiusCm = 150.0;
int32 HotspotThreshold = 16;
int32 ProbedCenters = 0;
int32 HotspotCount = 0;
int32 MaxClusterSize = 0;
FJsonArray Hotspots;

TArray<EObjectTypeQuery> DynamicTypes;
DynamicTypes.Add(EObjectTypeQuery::PhysicsBody);

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);
	for (int32 CompIdx = 0; CompIdx < Primitives.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Primitives[CompIdx];
		if (Prim == nullptr || !Prim.IsSimulatingPhysics() )
		{
			continue;
		}

		ProbedCenters++;
		FVector Center = Prim.GetWorldLocation();
		FCollisionQueryParams Params;
		TArray<FOverlapResult> Overlaps;
		World.OverlapMultiByChannel(Overlaps, Center, FQuat::Identity, ECollisionChannel::ECC_PhysicsBody, FCollisionShape::MakeSphere(float32(ProbeRadiusCm)), Params);

		int32 ClusterSize = Overlaps.Num();
		if (ClusterSize > MaxClusterSize)
		{
			MaxClusterSize = ClusterSize;
		}

		if (ClusterSize >= HotspotThreshold)
		{
			HotspotCount++;
			FJsonObject Item;
			Item.SetStringField("centerActor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("x", Center.X);
			Item.SetNumberField("y", Center.Y);
			Item.SetNumberField("z", Center.Z);
			Item.SetNumberField("overlappingPhysicsBodies", ClusterSize);
			Hotspots.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("probedAwakeBodies", ProbedCenters);
Report.SetNumberField("hotspotCount", HotspotCount);
Report.SetNumberField("maxClusterSize", MaxClusterSize);
Report.SetArrayField("hotspots", Hotspots);

if (HotspotCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} dense physics pileup hotspots with up to {} bodies in a 150 cm sphere.", HotspotCount, MaxClusterSize);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Probed {} awake bodies; max local cluster density was {}.", ProbedCenters, MaxClusterSize);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
