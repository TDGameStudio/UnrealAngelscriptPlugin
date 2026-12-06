/**
 * @version v1
 * @summary Compares instanced foliage component bounds against sampled landscape terrain elevation to detect foliage clusters detached after terrain sculpting.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-floating-or-buried-foliage-clusters-via-trace
 */
/**
 * @begin audit-floating-or-buried-foliage-clusters-via-trace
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

	if (!f"{Actor.GetClass().GetName()}".Contains("InstancedFoliageActor"))
	{
		continue;
	}

	TArray<UPrimitiveComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		UPrimitiveComponent Comp = Comps[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		FVector Origin = Comp.GetBoundsOrigin();
		FVector Extent = Comp.GetBoundsExtent();
		float64 ClusterBottomZ = Origin.Z - Extent.Z;

		for (int32 LandIdx = 0; LandIdx < Landscapes.Num(); ++LandIdx)
		{
			ALandscapeProxy Proxy = Landscapes[LandIdx];
			if (Proxy == nullptr)
			{
				continue;
			}

			TOptional<float32> HeightSample = Proxy.GetHeightAtLocation(Origin);
			if (HeightSample.IsSet())
			{
				InspectedClusters += 1;
				float64 GapCm = ClusterBottomZ - float64(HeightSample.GetValue());
				if (GapCm > FloatingClusterThresholdCm)
				{
					FJsonObject Item;
					Item.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
					Item.SetStringField("componentName", f"{Comp.GetName()}");
					Item.SetNumberField("gapAboveTerrainCm", GapCm);
					DetachedClusters.AddObject(Item);
				}
				break;
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetNumberField("inspectedFoliageClusters", InspectedClusters);
Report.SetNumberField("floatingClusterThresholdCm", FloatingClusterThresholdCm);
Report.SetNumberField("detachedClusterCount", DetachedClusters.Num());
Report.SetArrayField("detachedClusters", DetachedClusters);

if (DetachedClusters.Num() > 0)
{
	Warning(f"Detected {DetachedClusters.Num()} foliage clusters floating more than {FloatingClusterThresholdCm}cm above landscape.");
}
else
{
	Log(f"Checked {InspectedClusters} foliage clusters against landscape elevation with zero detached clusters.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
