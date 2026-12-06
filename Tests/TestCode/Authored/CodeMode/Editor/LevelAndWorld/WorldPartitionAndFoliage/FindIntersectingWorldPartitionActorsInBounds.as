/**
 * @version v1
 * @summary Queries World Partition actor descriptors intersecting a region of interest box and flags actors whose bounds spill far outside the query volume.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * find-intersecting-world-partition-actors-in-bounds
 */
/**
 * @begin find-intersecting-world-partition-actors-in-bounds
 * @summary Uses UWorldPartitionBlueprintLibrary::GetIntersectingActorDescs with an FBox region to report intersecting GUIDs, labels, and oversized spillover actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for World Partition bounds query.");
}

FVector QueryCenter = FVector(0.0, 0.0, 0.0);
FVector QueryExtent = FVector(12800.0, 12800.0, 6400.0);
FBox QueryBox = FBox(QueryCenter - QueryExtent, QueryCenter + QueryExtent);

TArray<FActorDesc> IntersectingDescs;
bool bOk = UWorldPartitionBlueprintLibrary::GetIntersectingActorDescs(QueryBox, IntersectingDescs);
if (!bOk)
{
	Warning("GetIntersectingActorDescs returned false for the requested query box.");
}

FJsonArray MatchingActors;
FJsonArray SpilloverActors;
const float64 MaxExpectedExtent = 25600.0;

for (int32 Index = 0; Index < IntersectingDescs.Num(); ++Index)
{
	FActorDesc Desc = IntersectingDescs[Index];
	FVector DescExtent = Desc.Bounds.GetExtent();
	float64 MaxAxis = Math::Max(DescExtent.X, Math::Max(DescExtent.Y, DescExtent.Z));

	FJsonObject Entry;
	Entry.SetStringField("guid", Desc.Guid.ToString());
	Entry.SetStringField("label", f"{Desc.Label}");
	Entry.SetStringField("runtimeGrid", f"{Desc.RuntimeGrid}");
	Entry.SetBoolField("isSpatiallyLoaded", Desc.bIsSpatiallyLoaded);
	Entry.SetNumberField("maxHalfExtentCm", MaxAxis);
	MatchingActors.AddObject(Entry);

	if (MaxAxis > MaxExpectedExtent)
	{
		SpilloverActors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetBoolField("querySucceeded", bOk);
Report.SetNumberField("intersectingCount", IntersectingDescs.Num());
Report.SetNumberField("spilloverCount", SpilloverActors.Num());
Report.SetArrayField("matchingActors", MatchingActors);
Report.SetArrayField("spilloverActors", SpilloverActors);

Log(f"Found {IntersectingDescs.Num()} intersecting World Partition actors ({SpilloverActors.Num()} spillover outliers).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
