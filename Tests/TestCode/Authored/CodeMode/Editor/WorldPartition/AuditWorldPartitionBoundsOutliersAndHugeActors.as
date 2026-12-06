/**
 * @version v1
 * @summary Identifies World Partition actors whose world-space bounding box exceeds 100 meters on any axis and therefore straddles excessive streaming cells.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-world-partition-bounds-outliers-and-huge-actors
 */
/**
 * @begin audit-world-partition-bounds-outliers-and-huge-actors
 * @summary Scans World Partition actor descriptors for spatially loaded actors whose AABB dimensions exceed 10000cm, flagging candidates for splitting or runtime grid promotion.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for World Partition bounds outlier audit.");
}

TArray<FActorDesc> AllDescs;
UWorldPartitionBlueprintLibrary::GetActorDescs(AllDescs);

const float64 MaxSingleAxisSizeCm = 10000.0;
FJsonArray HugeActors;
float64 LargestAxisFoundCm = 0.0;
FString LargestActorLabel = "None";

for (int32 Index = 0; Index < AllDescs.Num(); ++Index)
{
	FActorDesc Desc = AllDescs[Index];
	if (!Desc.bIsSpatiallyLoaded)
	{
		continue;
	}

	FVector Size = Desc.Bounds.GetSize();
	float64 MaxAxis = Math::Max(Size.X, Math::Max(Size.Y, Size.Z));
	if (MaxAxis > LargestAxisFoundCm)
	{
		LargestAxisFoundCm = MaxAxis;
		LargestActorLabel = f"{Desc.Label}";
	}

	if (MaxAxis > MaxSingleAxisSizeCm)
	{
		FJsonObject Outlier;
		Outlier.SetStringField("guid", Desc.Guid.ToString());
		Outlier.SetStringField("label", f"{Desc.Label}");
		Outlier.SetStringField("runtimeGrid", f"{Desc.RuntimeGrid}");
		Outlier.SetNumberField("sizeXCm", Size.X);
		Outlier.SetNumberField("sizeYCm", Size.Y);
		Outlier.SetNumberField("sizeZCm", Size.Z);
		HugeActors.AddObject(Outlier);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetNumberField("totalDescriptors", AllDescs.Num());
Report.SetNumberField("maxAllowedAxisCm", MaxSingleAxisSizeCm);
Report.SetNumberField("largestAxisFoundCm", LargestAxisFoundCm);
Report.SetStringField("largestActorLabel", LargestActorLabel);
Report.SetNumberField("hugeActorCount", HugeActors.Num());
Report.SetArrayField("hugeActors", HugeActors);

if (HugeActors.Num() > 0)
{
	Warning(f"Detected {HugeActors.Num()} oversized spatially loaded actors exceeding {MaxSingleAxisSizeCm}cm (largest: {LargestActorLabel} at {LargestAxisFoundCm}cm).");
}
else
{
	Log(f"No spatially loaded World Partition actors exceeded {MaxSingleAxisSizeCm}cm.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
