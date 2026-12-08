/**
 * @version v1
 * @summary Detects duplicate overlapping level actors of the same class placed at nearly identical transforms to prevent z-fighting and wasted draw calls.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-duplicate-overlapping-actors
 */
/**
 * @begin detect-duplicate-overlapping-actors
 * @summary Quantizes actor locations into spatial hash cells and compares same-class neighbors for near-identical position, rotation, and scale.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for duplicate actor detection.");
}

const float64 PositionTolerance = 1.0;
const float64 RotationTolerance = 0.5;
const float64 ScaleTolerance = 0.01;
const float64 CellSize = 10.0;

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

TMap<FString, int32> BucketHead;
TArray<int32> NextInBucket;
NextInBucket.SetNum(Actors.Num());
for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	NextInBucket[Idx] = -1;
}

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr || Actor.GetRootComponent() == nullptr)
	{
		continue;
	}

	FVector Loc = Actor.GetActorLocation();
	int32 CellX = FMath::FloorToInt(Loc.X / CellSize);
	int32 CellY = FMath::FloorToInt(Loc.Y / CellSize);
	int32 CellZ = FMath::FloorToInt(Loc.Z / CellSize);
	FString BucketKey = FString::Format("{}|{}|{}|{}", Actor.GetClass().GetName(), CellX, CellY, CellZ);

	int32 PrevHead = -1;
	if (BucketHead.Find(BucketKey, PrevHead))
	{
		NextInBucket[Idx] = PrevHead;
	}
	BucketHead.Add(BucketKey, Idx);
}

FJsonArray DuplicatePairs;
int32 PairCount = 0;

TArray<FString> BucketHeadKeys;
BucketHead.GetKeys(BucketHeadKeys);
for (int32 BucketKeyIdx = 0; BucketKeyIdx < BucketHeadKeys.Num(); ++BucketKeyIdx)
{
	FString BucketKey = BucketHeadKeys[BucketKeyIdx];
	int32 HeadIdx = BucketHead[BucketKey];
	TArray<int32> Indices;
	int32 Cursor = HeadIdx;
	while (Cursor >= 0)
	{
		Indices.Add(Cursor);
		Cursor = NextInBucket[Cursor];
	}
	if (Indices.Num() < 2)
	{
		continue;
	}

	for (int32 First = 0; First < Indices.Num(); ++First)
	{
		AActor ActorA = Actors[Indices[First]];
		FVector LocA = ActorA.GetActorLocation();
		FRotator RotA = ActorA.GetActorRotation();
		FVector ScaleA = ActorA.GetActorScale3D();

		for (int32 Second = First + 1; Second < Indices.Num(); ++Second)
		{
			AActor ActorB = Actors[Indices[Second]];
			if (LocA.Distance(ActorB.GetActorLocation()) > PositionTolerance)
			{
				continue;
			}
			if (!RotA.Equals(ActorB.GetActorRotation(), RotationTolerance))
			{
				continue;
			}
			if (!ScaleA.Equals(ActorB.GetActorScale3D(), ScaleTolerance))
			{
				continue;
			}

			PairCount += 1;
			FJsonObject Pair;
			Pair.SetStringField("className", FString::Format("{}", ActorA.GetClass().GetName()));
			Pair.SetStringField("actorA", ActorA.GetActorNameOrLabel());
			Pair.SetStringField("actorB", ActorB.GetActorNameOrLabel());
			Pair.SetNumberField("x", LocA.X);
			Pair.SetNumberField("y", LocA.Y);
			Pair.SetNumberField("z", LocA.Z);
			DuplicatePairs.AddObject(Pair);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("duplicatePairCount", PairCount);
Report.SetArrayField("duplicatePairs", DuplicatePairs);

UE_LOGFMT(LogAngelscript, Log, "Duplicate overlap audit found {} overlapping same-class actor pairs.", PairCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
