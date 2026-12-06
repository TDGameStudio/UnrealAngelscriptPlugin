/**
 * @version v1
 * @summary Blocks out a symmetrical multiplayer arena cover layout and verifies spawn-to-spawn sightline occlusion.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:PhysicsQuery
 *
 * blockout-symmetrical-arena-cover-layout
 */
/**
 * @begin blockout-symmetrical-arena-cover-layout
 * @summary Mirrors chest-high and full-height cover blocks across an arena axis and traces eye-height sightlines between opposing team spawns.
 * @topic CodeMode
 */
FVector ArenaCenter(0.0, 0.0, 0.0);
float64 ArenaLengthCm = 3200.0;
float64 ArenaWidthCm = 2200.0;
float64 EyeHeightCm = 165.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

// Define half-arena cover layout (mirrored across X = 0 for competitive symmetry)
TArray<FVector> HalfCoverOffsets;
TArray<FVector> HalfCoverSizes;
TArray<FString> HalfCoverTypes;

HalfCoverOffsets.Add(FVector(420.0, 0.0, 120.0));
HalfCoverSizes.Add(FVector(120.0, 360.0, 240.0));
HalfCoverTypes.Add("HighPillar");

HalfCoverOffsets.Add(FVector(880.0, 480.0, 60.0));
HalfCoverSizes.Add(FVector(90.0, 280.0, 120.0));
HalfCoverTypes.Add("LowWall");

HalfCoverOffsets.Add(FVector(880.0, -480.0, 60.0));
HalfCoverSizes.Add(FVector(90.0, 280.0, 120.0));
HalfCoverTypes.Add("LowWall");

HalfCoverOffsets.Add(FVector(1220.0, 0.0, 110.0));
HalfCoverSizes.Add(FVector(100.0, 420.0, 220.0));
HalfCoverTypes.Add("SpawnScreen");

int32 CoverSpawned = 0;

// Central objective pedestal
AStaticMeshActor CenterObj = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), ArenaCenter + FVector(0.0, 0.0, 65.0), FRotator::ZeroRotator));
if (CenterObj != nullptr)
{
	CenterObj.Modify();
	CenterObj.SetActorLabel("Arena_CenterObjectiveCover");
	CenterObj.Tags.Add(n"ArenaCover");
	CenterObj.SetActorScale3D(FVector(2.4, 2.4, 1.3));
	if (CenterObj.StaticMeshComponent != nullptr && CubeMesh != nullptr)
	{
		CenterObj.StaticMeshComponent.SetStaticMesh(CubeMesh);
	}
	CoverSpawned += 1;
}

for (int32 Side = 0; Side < 2; ++Side)
{
	float64 MirrorX = Side == 0 ? -1.0 : 1.0;
	FString TeamTag = Side == 0 ? "TeamA" : "TeamB";

	for (int32 Idx = 0; Idx < HalfCoverOffsets.Num(); ++Idx)
	{
		FVector Pos = ArenaCenter + FVector(HalfCoverOffsets[Idx].X * MirrorX, HalfCoverOffsets[Idx].Y * MirrorX, HalfCoverOffsets[Idx].Z);
		AStaticMeshActor Block = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), Pos, FRotator::ZeroRotator));
		if (Block != nullptr)
		{
			Block.Modify();
			Block.SetActorLabel(f"Arena_{TeamTag}_{HalfCoverTypes[Idx]}_{Idx}");
			Block.Tags.Add(n"ArenaCover");
			Block.SetActorScale3D(HalfCoverSizes[Idx] / 100.0);
			if (Block.StaticMeshComponent != nullptr && CubeMesh != nullptr)
			{
				Block.StaticMeshComponent.SetStaticMesh(CubeMesh);
			}
			CoverSpawned += 1;
		}
	}
}

// Verify spawn-to-spawn direct sightlines across 3 lanes (center, left flank, right flank)
TArray<float64> LaneOffsetsY;
LaneOffsetsY.Add(0.0);
LaneOffsetsY.Add(-600.0);
LaneOffsetsY.Add(600.0);

int32 BlockedLanes = 0;
FJsonArray SightlineResults;
for (int32 LaneIdx = 0; LaneIdx < LaneOffsetsY.Num(); ++LaneIdx)
{
	FVector StartPos = ArenaCenter + FVector(-ArenaLengthCm * 0.45, LaneOffsetsY[LaneIdx], EyeHeightCm);
	FVector EndPos = ArenaCenter + FVector(ArenaLengthCm * 0.45, LaneOffsetsY[LaneIdx], EyeHeightCm);

	FHitResult Hit;
	TArray<AActor> IgnoreActors;
	bool bBlocked = System::LineTraceSingleByChannel(StartPos, EndPos, ETraceTypeQuery::Visibility, false, IgnoreActors, EDrawDebugTrace::None, Hit, true);
	if (bBlocked)
	{
		BlockedLanes += 1;
	}

	FJsonObject LaneEntry;
	LaneEntry.SetNumberField("laneY", LaneOffsetsY[LaneIdx]);
	LaneEntry.SetBoolField("spawnSightlineBlocked", bBlocked);
	SightlineResults.AddObject(LaneEntry);
}

FJsonObject Report;
Report.SetNumberField("arenaLengthCm", ArenaLengthCm);
Report.SetNumberField("arenaWidthCm", ArenaWidthCm);
Report.SetNumberField("coverActorsSpawned", CoverSpawned);
Report.SetNumberField("blockedSpawnLanes", BlockedLanes);
Report.SetArrayField("sightlines", SightlineResults);

Log(f"Generated symmetrical arena cover layout ({CoverSpawned} blocks); {BlockedLanes}/{LaneOffsetsY.Num()} direct spawn sightlines occluded.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
