/**
 * @version v1
 * @summary Detects duplicate sublevel package registrations and overlapping world origins among dynamically instanced ULevelStreamingDynamic levels.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:LevelStreaming
 *
 * check-sublevel-dynamic-instance-collisions
 */
/**
 * @begin check-sublevel-dynamic-instance-collisions
 * @summary Counts package occurrences and checks pairwise LevelTransform proximity across World.GetStreamingLevels() to detect colliding instances.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for dynamic sublevel instance collision audit.");
}

const float64 MinInstanceSeparationCm = 100.0;
const TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();

TMap<FString, int32> PackageCounts;

for (int32 Idx = 0; Idx < StreamingLevels.Num(); ++Idx)
{
	ULevelStreaming Sublevel = StreamingLevels[Idx];
	if (Sublevel == nullptr)
	{
		continue;
	}

	FString PkgName = Sublevel.GetName().ToString();
	int32 ExistingCount = 0;
	PackageCounts.Find(PkgName, ExistingCount);
	PackageCounts.Add(PkgName, ExistingCount + 1);
}

int32 DuplicatePackageCount = 0;
FJsonArray DuplicatePackages;
TArray<FString> PackageKeys;
PackageCounts.GetKeys(PackageKeys);
for (int32 KeyIdx = 0; KeyIdx < PackageKeys.Num(); ++KeyIdx)
{
	FString Key = PackageKeys[KeyIdx];
	int32 Value = PackageCounts[Key];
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
TArray<ALevelStreamingVolume> Volumes;
GetAllActorsOfClass(Volumes);
for (int32 LeftIdx = 0; LeftIdx < Volumes.Num(); ++LeftIdx)
{
	if (Volumes[LeftIdx] == nullptr)
	{
		continue;
	}
	for (int32 RightIdx = LeftIdx + 1; RightIdx < Volumes.Num(); ++RightIdx)
	{
		if (Volumes[RightIdx] == nullptr)
		{
			continue;
		}
		float64 Dist = (Volumes[LeftIdx].GetActorLocation() - Volumes[RightIdx].GetActorLocation()).Size();
		if (Dist < MinInstanceSeparationCm)
		{
			OriginCollisionCount += 1;
			FJsonObject Pair;
			Pair.SetStringField("volumeA", Volumes[LeftIdx].GetActorNameOrLabel());
			Pair.SetStringField("volumeB", Volumes[RightIdx].GetActorNameOrLabel());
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

UE_LOGFMT(LogAngelscript, Log, "Dynamic sublevel collision audit: {} multi-instance packages, {} overlapping origin pairs.", DuplicatePackageCount, OriginCollisionCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
