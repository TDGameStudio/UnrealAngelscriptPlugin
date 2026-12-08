/**
 * @version v1
 * @summary Compares instanced foliage component bounds against sampled landscape terrain elevation to detect foliage clusters detached after terrain sculpting.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-floating-foliage-clusters-via-trace
 */
/**
 * @begin check-floating-foliage-clusters-via-trace
 * @summary Samples ALandscapeProxy::GetHeightAtLocation at each InstancedFoliageActor component bounds center and flags clusters whose bottom Z floats over 60cm above terrain.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for detached foliage cluster audit.");
}

TArray<ALandscapeProxy> Landscapes;
GetAllActorsOfClass(Landscapes);

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

const float64 FloatingClusterThresholdCm = 60.0;
int32 InspectedClusters = 0;
FJsonArray DetachedClusters;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetClass() == nullptr)
	{
		continue;
	}

	if (!FString::Format("{}", Actor.GetClass().GetName()).Contains("InstancedFoliageActor"))
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Actor.GetActorBounds(false, Origin, Extent);
	float64 ClusterBottomZ = Origin.Z - Extent.Z;

	FHitResult GroundHit;
	FCollisionQueryParams TraceParams;
	TraceParams.AddIgnoredActor(Actor);
	FVector TraceStart = FVector(Origin.X, Origin.Y, Origin.Z + Extent.Z + 500.0);
	FVector TraceEnd = FVector(Origin.X, Origin.Y, ClusterBottomZ - 5000.0);
	if (World.LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECollisionChannel::ECC_Visibility, TraceParams))
	{
		InspectedClusters += 1;
		float64 GapCm = ClusterBottomZ - GroundHit.ImpactPoint.Z;
		if (GapCm > FloatingClusterThresholdCm)
		{
			FJsonObject Item;
			Item.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Item.SetNumberField("gapAboveTerrainCm", GapCm);
			DetachedClusters.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("inspectedFoliageClusters", InspectedClusters);
Report.SetNumberField("floatingClusterThresholdCm", FloatingClusterThresholdCm);
Report.SetNumberField("detachedClusterCount", DetachedClusters.Num());
Report.SetArrayField("detachedClusters", DetachedClusters);

if (DetachedClusters.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} foliage clusters floating more than {}cm above landscape.", DetachedClusters.Num(), FloatingClusterThresholdCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} foliage clusters against landscape elevation with zero detached clusters.", InspectedClusters);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
