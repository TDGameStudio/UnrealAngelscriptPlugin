/**
 * @version v1
 * @summary Unpins and unloads spatially loaded World Partition actors outside the active work zone to reclaim editor memory.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * unload-and-unpin-non-critical-world-partition-actors
 */
/**
 * @begin unload-and-unpin-non-critical-world-partition-actors
 * @summary Filters all World Partition actor descriptors outside a keep-loaded safety box and calls UnpinActors and UnloadActors on matching GUIDs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for World Partition cleanup.");
}

FBox KeepLoadedZone = FBox(FVector(-15000.0, -15000.0, -5000.0), FVector(15000.0, 15000.0, 10000.0));
TArray<FActorDesc> AllDescs;
bool bQueried = UWorldPartitionBlueprintLibrary::GetActorDescs(AllDescs);

TArray<FGuid> GuidsToUnload;
int32 KeptInsideZone = 0;
int32 KeptAlwaysLoaded = 0;

for (int32 Index = 0; Index < AllDescs.Num(); ++Index)
{
	FActorDesc Desc = AllDescs[Index];
	if (!Desc.bIsSpatiallyLoaded)
	{
		KeptAlwaysLoaded += 1;
		continue;
	}

	if (KeepLoadedZone.Intersect(Desc.Bounds))
	{
		KeptInsideZone += 1;
		continue;
	}

	GuidsToUnload.Add(Desc.Guid);
}

if (GuidsToUnload.Num() > 0)
{
	UWorldPartitionBlueprintLibrary::UnpinActors(GuidsToUnload);
	UWorldPartitionBlueprintLibrary::UnloadActors(GuidsToUnload);
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetBoolField("querySucceeded", bQueried);
Report.SetNumberField("totalDescriptors", AllDescs.Num());
Report.SetNumberField("keptInsideZone", KeptInsideZone);
Report.SetNumberField("keptAlwaysLoaded", KeptAlwaysLoaded);
Report.SetNumberField("unpinnedAndUnloadedCount", GuidsToUnload.Num());

Log(f"Unpinned and unloaded {GuidsToUnload.Num()} out-of-zone World Partition actors; kept {KeptInsideZone} in-zone and {KeptAlwaysLoaded} always-loaded.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
