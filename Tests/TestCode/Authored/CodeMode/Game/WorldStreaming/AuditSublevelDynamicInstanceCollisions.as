/**
 * @version v1
 * @summary Detects duplicate sublevel package registrations and overlapping world origins among dynamically instanced ULevelStreamingDynamic levels.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:LevelStreaming
 *
 * audit-sublevel-dynamic-instance-collisions
 */
/**
 * @begin audit-sublevel-dynamic-instance-collisions
 * @summary Counts package occurrences and checks pairwise LevelTransform proximity across World.GetStreamingLevels() to detect colliding instances.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for dynamic sublevel instance collision audit.");
}

const float64 MinInstanceSeparationCm = 100.0;
TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();

TMap<FString, int32> PackageCounts;
TArray<FString> PackageNames;
TArray<FVector> Origins;

for (int32 Idx = 0; Idx < StreamingLevels.Num(); ++Idx)
{
	ULevelStreaming Sublevel = StreamingLevels[Idx];
	if (Sublevel == nullptr)
	{
		continue;
	}

	FString PkgName = f"{Sublevel.GetWorldAssetPackageFName()}";
	int32 ExistingCount = 0;
	PackageCounts.Find(PkgName, ExistingCount);
	PackageCounts.Add(PkgName, ExistingCount + 1);

	PackageNames.Add(PkgName);
	Origins.Add(Sublevel.LevelTransform.GetLocation());
}

int32 DuplicatePackageCount = 0;
FJsonArray DuplicatePackages;
for (auto Key, auto Value : PackageCounts)
{
	if (Value > 1)
	{
		DuplicatePackageCount += 1;
		FJsonObject Item;
		Item.SetStringField("packageName", Key);
		Item.SetNumberField("instanceCount", Value);
		DuplicatePackages.AddObject(Item);
	}
}

int32 OriginCollisionCount = 0;
FJsonArray OriginCollisions;
for (int32 LeftIdx = 0; LeftIdx < Origins.Num(); ++LeftIdx)
{
	for (int32 RightIdx = LeftIdx + 1; RightIdx < Origins.Num(); ++RightIdx)
	{
		if (PackageNames[LeftIdx] != PackageNames[RightIdx])
		{
			continue;
		}
		float64 Dist = (Origins[LeftIdx] - Origins[RightIdx]).Size();
		if (Dist < MinInstanceSeparationCm)
		{
			OriginCollisionCount += 1;
			FJsonObject Pair;
			Pair.SetStringField("packageName", PackageNames[LeftIdx]);
			Pair.SetNumberField("separationCm", Dist);
			OriginCollisions.AddObject(Pair);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalStreamingLevels", StreamingLevels.Num());
Report.SetNumberField("duplicatePackageCount", DuplicatePackageCount);
Report.SetNumberField("originCollisionCount", OriginCollisionCount);
Report.SetArrayField("duplicatePackages", DuplicatePackages);
Report.SetArrayField("originCollisions", OriginCollisions);

Log(f"Dynamic sublevel collision audit: {DuplicatePackageCount} multi-instance packages, {OriginCollisionCount} overlapping origin pairs.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
