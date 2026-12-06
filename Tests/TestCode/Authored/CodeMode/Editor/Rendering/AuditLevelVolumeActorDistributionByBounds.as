/**
 * @version v1
 * @summary Builds a spatial breakdown of all level volumes by class name and flags volumes placed outside world bounds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-level-volume-actor-distribution-by-bounds
 */
/**
 * @begin audit-level-volume-actor-distribution-by-bounds
 * @summary Classifies every AVolume actor in the current world, tracks the largest bounding extent, and flags out-of-world outliers.
 * @topic CodeMode
 */
const float MaxSafeWorldCoordCm = 1000000.0;

TArray<AVolume> AllVolumes;
GetAllActorsOfClass(AllVolumes);

TMap<FString, int32> ClassCounts;
FJsonArray OutOfBoundsVolumes;
FString LargestVolumeActor = "";
float LargestExtentRadius = 0.0;

for (int32 Index = 0; Index < AllVolumes.Num(); ++Index)
{
	AVolume Vol = AllVolumes[Index];
	if (Vol == nullptr)
	{
		continue;
	}

	FString ClassName = Vol.GetClass().GetName();
	if (ClassCounts.Contains(ClassName))
	{
		ClassCounts[ClassName] = ClassCounts[ClassName] + 1;
	}
	else
	{
		ClassCounts.Add(ClassName, 1);
	}

	FVector Origin;
	FVector Extent;
	Vol.GetActorBounds(false, Origin, Extent);
	float Radius = Extent.Size();
	if (Radius > LargestExtentRadius)
	{
		LargestExtentRadius = Radius;
		LargestVolumeActor = Vol.GetActorNameOrLabel();
	}

	bool bOutOfWorld =
		Math::Abs(Origin.X) > MaxSafeWorldCoordCm ||
		Math::Abs(Origin.Y) > MaxSafeWorldCoordCm ||
		Math::Abs(Origin.Z) > MaxSafeWorldCoordCm;

	if (bOutOfWorld)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Vol.GetActorNameOrLabel());
		Item.SetStringField("className", ClassName);
		Item.SetNumberField("originX", Origin.X);
		Item.SetNumberField("originY", Origin.Y);
		Item.SetNumberField("originZ", Origin.Z);
		OutOfBoundsVolumes.AddObject(Item);
	}
}

FJsonObject Histogram;
for (auto MapKey, auto MapValue : ClassCounts)
{
	Histogram.SetNumberField(MapKey, MapValue);
}

Log(f"Cataloged {AllVolumes.Num()} level volumes across {ClassCounts.Num()} classes ({OutOfBoundsVolumes.Num()} out of world bounds).");

FJsonObject Report;
Report.SetNumberField("totalVolumes", AllVolumes.Num());
Report.SetNumberField("distinctVolumeClasses", ClassCounts.Num());
Report.SetStringField("largestVolumeActor", LargestVolumeActor);
Report.SetNumberField("largestExtentRadiusCm", LargestExtentRadius);
Report.SetNumberField("outOfWorldCount", OutOfBoundsVolumes.Num());
Report.SetObjectField("classHistogram", Histogram);
Report.SetArrayField("outOfWorldVolumes", OutOfBoundsVolumes);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
