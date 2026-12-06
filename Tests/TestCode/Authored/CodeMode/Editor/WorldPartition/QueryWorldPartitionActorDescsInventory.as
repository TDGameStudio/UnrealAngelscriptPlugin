/**
 * @version v1
 * @summary Inventories all World Partition actor descriptors to report class distribution, spatial loading split, and runtime grid counts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * query-world-partition-actor-descs-inventory
 */
/**
 * @begin query-world-partition-actor-descs-inventory
 * @summary Queries UWorldPartitionBlueprintLibrary::GetActorDescs and summarizes spatially loaded versus always loaded actors by runtime grid and class path.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for World Partition inventory.");
}

TArray<FActorDesc> ActorDescs;
bool bQueried = UWorldPartitionBlueprintLibrary::GetActorDescs(ActorDescs);
if (!bQueried)
{
	Warning(f"World {World.GetName()} is not World Partition enabled or returned no actor descriptors.");
}

int32 SpatiallyLoadedCount = 0;
int32 AlwaysLoadedCount = 0;
int32 WithDataLayersCount = 0;
TMap<FString, int32> GridHistogram;
TMap<FString, int32> ClassHistogram;

for (int32 Index = 0; Index < ActorDescs.Num(); ++Index)
{
	FActorDesc Desc = ActorDescs[Index];
	if (Desc.bIsSpatiallyLoaded)
	{
		SpatiallyLoadedCount += 1;
	}
	else
	{
		AlwaysLoadedCount += 1;
	}

	if (Desc.DataLayers.Num() > 0)
	{
		WithDataLayersCount += 1;
	}

	FString GridKey = Desc.RuntimeGrid.IsNone() ? "DefaultGrid" : f"{Desc.RuntimeGrid}";
	int32 PrevGridCount = 0;
	GridHistogram.Find(GridKey, PrevGridCount);
	GridHistogram.Add(GridKey, PrevGridCount + 1);

	FString ClassKey = f"{Desc.Class.AssetName}";
	if (ClassKey.IsEmpty())
	{
		ClassKey = "UnknownClass";
	}
	int32 PrevClassCount = 0;
	ClassHistogram.Find(ClassKey, PrevClassCount);
	ClassHistogram.Add(ClassKey, PrevClassCount + 1);
}

FJsonObject GridJson;
for (auto MapKey, auto MapValue : GridHistogram)
{
	GridJson.SetNumberField(MapKey, MapValue);
}

FJsonObject ClassJson;
for (auto MapKey, auto MapValue : ClassHistogram)
{
	ClassJson.SetNumberField(MapKey, MapValue);
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetBoolField("isWorldPartitionEnabled", bQueried);
Report.SetNumberField("totalActorDescs", ActorDescs.Num());
Report.SetNumberField("spatiallyLoadedCount", SpatiallyLoadedCount);
Report.SetNumberField("alwaysLoadedCount", AlwaysLoadedCount);
Report.SetNumberField("withDataLayersCount", WithDataLayersCount);
Report.SetObjectField("runtimeGridCounts", GridJson);
Report.SetObjectField("classCounts", ClassJson);

Log(f"World Partition inventory found {ActorDescs.Num()} actor descriptors ({SpatiallyLoadedCount} spatially loaded, {AlwaysLoadedCount} always loaded).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
