/**
 * @version v1
 * @summary Loads and pins World Partition actor descriptors inside a target working volume for focused level editing.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * pin-and-load-world-partition-region-actors
 */
/**
 * @begin pin-and-load-world-partition-region-actors
 * @summary Queries intersecting actor descriptors in a landmark working region, filters spatially loaded actors, and invokes LoadActors and PinActors on their GUIDs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for World Partition region loading.");
}

FBox WorkRegion = FBox(FVector(-6400.0, -6400.0, -2000.0), FVector(6400.0, 6400.0, 6000.0));
TArray<FActorDesc> RegionDescs;
bool bQueried = UWorldPartitionBlueprintLibrary::GetIntersectingActorDescs(WorkRegion, RegionDescs);

TArray<FGuid> GuidsToLoad;
FJsonArray LoadedLabels;
int32 SkippedAlwaysLoaded = 0;

for (int32 Index = 0; Index < RegionDescs.Num(); ++Index)
{
	FActorDesc Desc = RegionDescs[Index];
	if (!Desc.bIsSpatiallyLoaded)
	{
		SkippedAlwaysLoaded += 1;
		continue;
	}

	GuidsToLoad.Add(Desc.Guid);
	LoadedLabels.AddString(f"{Desc.Label}");
}

if (GuidsToLoad.Num() > 0)
{
	UWorldPartitionBlueprintLibrary::LoadActors(GuidsToLoad);
	UWorldPartitionBlueprintLibrary::PinActors(GuidsToLoad);
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetBoolField("querySucceeded", bQueried);
Report.SetNumberField("regionDescCount", RegionDescs.Num());
Report.SetNumberField("loadedAndPinnedCount", GuidsToLoad.Num());
Report.SetNumberField("skippedAlwaysLoadedCount", SkippedAlwaysLoaded);
Report.SetArrayField("loadedLabels", LoadedLabels);

Log(f"Loaded and pinned {GuidsToLoad.Num()} spatially loaded World Partition actors in the target work region.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
