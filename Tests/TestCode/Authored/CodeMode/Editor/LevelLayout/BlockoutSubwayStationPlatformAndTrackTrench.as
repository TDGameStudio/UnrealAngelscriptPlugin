/**
 * @version v1
 * @summary Blocks out a sunken twin-track subway station with central island platform, vaulted roof ribs, and mezzanine concourse.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * blockout-subway-station-platform-and-track-trench
 */
/**
 * @begin blockout-subway-station-platform-and-track-trench
 * @summary Spawns a sunken rail bed, elevated central island platform, structural tunnel ribs, and an overhead concourse mezzanine for a subway station greybox.
 * @topic CodeMode
 */
FVector StationOrigin(0.0, 0.0, 0.0);
float64 StationLengthCm = 4800.0;
float64 PlatformWidthCm = 760.0;
float64 TrackTrenchWidthCm = 420.0;
float64 PlatformHeightCm = 115.0;
float64 VaultHeightCm = 640.0;
int32 RibCount = 9;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

int32 SpawnedCount = 0;
float64 TotalStationWidthCm = PlatformWidthCm + (TrackTrenchWidthCm * 2.0);

// Sunken track bed slab
AStaticMeshActor TrackBed = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), StationOrigin + FVector(0.0, 0.0, -25.0), FRotator::ZeroRotator));
if (TrackBed != nullptr)
{
	TrackBed.Modify();
	TrackBed.SetActorLabel("Subway_TrackBedSlab");
	TrackBed.Tags.Add(n"GreyboxSubway");
	TrackBed.SetActorScale3D(FVector(StationLengthCm / 100.0, TotalStationWidthCm / 100.0, 0.5));
	if (TrackBed.StaticMeshComponent != nullptr && CubeMesh != nullptr)
	{
		TrackBed.StaticMeshComponent.SetStaticMesh(CubeMesh);
	}
	SpawnedCount += 1;
}

// Elevated central passenger island platform
AStaticMeshActor Island = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), StationOrigin + FVector(0.0, 0.0, PlatformHeightCm * 0.5), FRotator::ZeroRotator));
if (Island != nullptr)
{
	Island.Modify();
	Island.SetActorLabel("Subway_CentralIslandPlatform");
	Island.Tags.Add(n"GreyboxSubway");
	Island.SetActorScale3D(FVector((StationLengthCm - 300.0) / 100.0, PlatformWidthCm / 100.0, PlatformHeightCm / 100.0));
	if (Island.StaticMeshComponent != nullptr && CubeMesh != nullptr)
	{
		Island.StaticMeshComponent.SetStaticMesh(CubeMesh);
	}
	SpawnedCount += 1;
}

// Outer tunnel retaining walls flanking both track trenches
for (int32 Side = 0; Side < 2; ++Side)
{
	float64 WallY = (Side == 0 ? -1.0 : 1.0) * (TotalStationWidthCm * 0.5 + 30.0);
	AStaticMeshActor TunnelWall = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), StationOrigin + FVector(0.0, WallY, VaultHeightCm * 0.5), FRotator::ZeroRotator));
	if (TunnelWall != nullptr)
	{
		TunnelWall.Modify();
		TunnelWall.SetActorLabel(f"Subway_OuterTunnelWall_{Side}");
		TunnelWall.Tags.Add(n"GreyboxSubway");
		TunnelWall.SetActorScale3D(FVector(StationLengthCm / 100.0, 0.6, VaultHeightCm / 100.0));
		if (TunnelWall.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			TunnelWall.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		SpawnedCount += 1;
	}
}

// Overhead structural roof ribs and platform support columns
float64 RibSpacingCm = StationLengthCm / float64(RibCount);
for (int32 RibIdx = 0; RibIdx < RibCount; ++RibIdx)
{
	float64 PosX = (-StationLengthCm * 0.5) + ((float64(RibIdx) + 0.5) * RibSpacingCm);

	AStaticMeshActor Beam = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), StationOrigin + FVector(PosX, 0.0, VaultHeightCm), FRotator::ZeroRotator));
	if (Beam != nullptr)
	{
		Beam.Modify();
		Beam.SetActorLabel(f"Subway_VaultRib_{RibIdx}");
		Beam.Tags.Add(n"GreyboxSubway");
		Beam.SetActorScale3D(FVector(0.7, TotalStationWidthCm / 100.0, 0.65));
		if (Beam.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Beam.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		SpawnedCount += 1;
	}

	AStaticMeshActor Pillar = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), StationOrigin + FVector(PosX, 0.0, PlatformHeightCm + ((VaultHeightCm - PlatformHeightCm) * 0.5)), FRotator::ZeroRotator));
	if (Pillar != nullptr)
	{
		Pillar.Modify();
		Pillar.SetActorLabel(f"Subway_PlatformColumn_{RibIdx}");
		Pillar.Tags.Add(n"GreyboxSubway");
		Pillar.SetActorScale3D(FVector(0.65, 0.65, (VaultHeightCm - PlatformHeightCm) / 100.0));
		if (Pillar.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Pillar.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		SpawnedCount += 1;
	}
}

// Overhead mezzanine concourse bridge spanning the center of the station
AStaticMeshActor Mezzanine = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), StationOrigin + FVector(0.0, 0.0, 390.0), FRotator::ZeroRotator));
if (Mezzanine != nullptr)
{
	Mezzanine.Modify();
	Mezzanine.SetActorLabel("Subway_ConcourseMezzanine");
	Mezzanine.Tags.Add(n"GreyboxSubway");
	Mezzanine.SetActorScale3D(FVector(9.5, TotalStationWidthCm / 100.0, 0.4));
	if (Mezzanine.StaticMeshComponent != nullptr && CubeMesh != nullptr)
	{
		Mezzanine.StaticMeshComponent.SetStaticMesh(CubeMesh);
	}
	SpawnedCount += 1;
}

FJsonObject Report;
Report.SetNumberField("stationLengthCm", StationLengthCm);
Report.SetNumberField("totalWidthCm", TotalStationWidthCm);
Report.SetNumberField("ribCount", RibCount);
Report.SetNumberField("spawnedActors", SpawnedCount);

Log(f"Blocked out twin-track subway station ({StationLengthCm}x{TotalStationWidthCm} cm) with {RibCount} roof ribs and mezzanine ({SpawnedCount} actors).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
