/**
 * @version v1
 * @summary Populates dining and office furniture clusters by placing chairs and tabletop centerpiece props around tagged table anchors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * populate-dining-and-office-furniture-clusters
 */
/**
 * @begin populate-dining-and-office-furniture-clusters
 * @summary Iterates TableAnchor actors, measures each table bounding box, and spawns inward-facing chairs plus tabletop props with deterministic organic yaw jitter.
 * @topic CodeMode
 */
TArray<AActor> TableAnchors;
GetAllActorsOfClassWithTag(n"TableAnchor", TableAnchors);

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));
UStaticMesh CylinderMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cylinder.Cylinder"));

float64 ChairClearanceCm = 52.0;
float64 ChairSeatHeightCm = 46.0;
int32 ClustersPopulated = 0;
int32 ChairsSpawned = 0;
int32 CenterpiecesSpawned = 0;
FJsonArray ClusterReports;

for (int32 TIdx = 0; TIdx < TableAnchors.Num(); ++TIdx)
{
	AActor Table = TableAnchors[TIdx];
	if (Table == nullptr)
	{
		continue;
	}

	FVector BoundsOrigin;
	FVector BoundsExtent;
	Table.GetActorBounds(true, BoundsOrigin, BoundsExtent);
	if (BoundsExtent.X < 25.0 || BoundsExtent.Y < 25.0)
	{
		BoundsOrigin = Table.GetActorLocation();
		BoundsExtent = FVector(95.0, 55.0, 38.0);
	}

	float64 FloorZ = BoundsOrigin.Z - BoundsExtent.Z;
	float64 TableTopZ = BoundsOrigin.Z + BoundsExtent.Z;
	int32 SeatsPerLongSide = Math::Max(1, int32(Math::Floor((BoundsExtent.X * 2.0) / 85.0)));
	int32 ClusterChairs = 0;

	// Place chairs along both long sides facing inward toward the table centerline
	for (int32 Side = 0; Side < 2; ++Side)
	{
		float64 SignY = Side == 0 ? -1.0 : 1.0;
		float64 BaseYaw = Side == 0 ? 90.0 : -90.0;
		float64 ChairY = BoundsOrigin.Y + (SignY * (BoundsExtent.Y + ChairClearanceCm));

		for (int32 SeatIdx = 0; SeatIdx < SeatsPerLongSide; ++SeatIdx)
		{
			float64 Frac = (float64(SeatIdx) + 0.5) / float64(SeatsPerLongSide);
			float64 ChairX = (BoundsOrigin.X - BoundsExtent.X) + (Frac * BoundsExtent.X * 2.0);

			// Deterministic organic yaw jitter (-11 to +11 deg) and slight pull-out offset
			int32 Seed = (TIdx * 31) + (Side * 13) + (SeatIdx * 7);
			float64 YawJitter = float64((Seed % 23) - 11);
			float64 PullOutOffset = float64((Seed % 9) * 2);

			FVector ChairPos(ChairX, ChairY + (SignY * PullOutOffset), FloorZ + (ChairSeatHeightCm * 0.5));
			FRotator ChairRot(0.0, BaseYaw + YawJitter, 0.0);

			AStaticMeshActor Chair = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), ChairPos, ChairRot));
			if (Chair != nullptr)
			{
				Chair.Modify();
				Chair.SetActorLabel(f"{Table.GetActorNameOrLabel()}_Chair_{Side}_{SeatIdx}");
				Chair.Tags.Add(n"SetDressing");
				Chair.Tags.Add(n"FurnitureCluster");
				Chair.SetActorScale3D(FVector(0.48, 0.48, ChairSeatHeightCm / 100.0));
				if (Chair.StaticMeshComponent != nullptr && CubeMesh != nullptr)
				{
					Chair.StaticMeshComponent.SetStaticMesh(CubeMesh);
				}
				ChairsSpawned += 1;
				ClusterChairs += 1;
			}
		}
	}

	// Place centerpiece prop (lamp/vase/monitor stand) on tabletop
	AStaticMeshActor Centerpiece = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), FVector(BoundsOrigin.X, BoundsOrigin.Y, TableTopZ + 18.0), FRotator::ZeroRotator));
	if (Centerpiece != nullptr)
	{
		Centerpiece.Modify();
		Centerpiece.SetActorLabel(f"{Table.GetActorNameOrLabel()}_Centerpiece");
		Centerpiece.Tags.Add(n"SetDressing");
		Centerpiece.SetActorScale3D(FVector(0.28, 0.28, 0.36));
		if (Centerpiece.StaticMeshComponent != nullptr && CylinderMesh != nullptr)
		{
			Centerpiece.StaticMeshComponent.SetStaticMesh(CylinderMesh);
		}
		CenterpiecesSpawned += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("tableAnchor", Table.GetActorNameOrLabel());
	Entry.SetNumberField("chairsPlaced", ClusterChairs);
	ClusterReports.AddObject(Entry);
	ClustersPopulated += 1;
}

FJsonObject Report;
Report.SetNumberField("tableAnchorsFound", TableAnchors.Num());
Report.SetNumberField("clustersPopulated", ClustersPopulated);
Report.SetNumberField("chairsSpawned", ChairsSpawned);
Report.SetNumberField("centerpiecesSpawned", CenterpiecesSpawned);
Report.SetArrayField("clusters", ClusterReports);

Log(f"Populated {ClustersPopulated} furniture clusters with {ChairsSpawned} chairs and {CenterpiecesSpawned} tabletop props.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
