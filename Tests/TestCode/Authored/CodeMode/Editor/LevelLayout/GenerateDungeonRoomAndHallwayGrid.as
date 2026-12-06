/**
 * @version v1
 * @summary Generates a deterministic dungeon room-and-hallway blockout grid with carved L-shaped connecting corridors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * generate-dungeon-room-and-hallway-grid
 */
/**
 * @begin generate-dungeon-room-and-hallway-grid
 * @summary Carves four non-overlapping rectangular rooms and connecting L-shaped hallways into a 16x16 dungeon tilemap and spawns floor and perimeter wall actors.
 * @topic CodeMode
 */
int32 MapCols = 16;
int32 MapRows = 16;
float64 TileSizeCm = 300.0;
float64 WallHeightCm = 340.0;

// Flat tile occupancy: 0 = solid rock, 1 = room floor, 2 = hallway floor
TArray<int32> Tiles;
for (int32 Cell = 0; Cell < MapCols * MapRows; ++Cell)
{
	Tiles.Add(0);
}

// Parallel arrays describing 4 deterministic non-overlapping rooms (X0, Y0, W, H)
TArray<int32> RoomX;
TArray<int32> RoomY;
TArray<int32> RoomW;
TArray<int32> RoomH;
RoomX.Add(1); RoomY.Add(1); RoomW.Add(4); RoomH.Add(4);
RoomX.Add(10); RoomY.Add(1); RoomW.Add(5); RoomH.Add(4);
RoomX.Add(2); RoomY.Add(10); RoomW.Add(5); RoomH.Add(4);
RoomX.Add(10); RoomY.Add(9); RoomW.Add(5); RoomH.Add(5);

// Carve rooms
for (int32 RIdx = 0; RIdx < RoomX.Num(); ++RIdx)
{
	for (int32 Y = RoomY[RIdx]; Y < RoomY[RIdx] + RoomH[RIdx]; ++Y)
	{
		for (int32 X = RoomX[RIdx]; X < RoomX[RIdx] + RoomW[RIdx]; ++X)
		{
			Tiles[Y * MapCols + X] = 1;
		}
	}
}

// Carve L-shaped hallways linking sequential room centers
int32 HallwayTilesCarved = 0;
for (int32 RIdx = 0; RIdx < RoomX.Num() - 1; ++RIdx)
{
	int32 StartX = RoomX[RIdx] + (RoomW[RIdx] / 2);
	int32 StartY = RoomY[RIdx] + (RoomH[RIdx] / 2);
	int32 EndX = RoomX[RIdx + 1] + (RoomW[RIdx + 1] / 2);
	int32 EndY = RoomY[RIdx + 1] + (RoomH[RIdx + 1] / 2);

	int32 CurX = StartX;
	while (CurX != EndX)
	{
		if (Tiles[StartY * MapCols + CurX] == 0)
		{
			Tiles[StartY * MapCols + CurX] = 2;
			HallwayTilesCarved += 1;
		}
		CurX += (EndX > CurX) ? 1 : -1;
	}

	int32 CurY = StartY;
	while (CurY != EndY)
	{
		if (Tiles[CurY * MapCols + EndX] == 0)
		{
			Tiles[CurY * MapCols + EndX] = 2;
			HallwayTilesCarved += 1;
		}
		CurY += (EndY > CurY) ? 1 : -1;
	}
}

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

int32 FloorActorsSpawned = 0;
int32 WallActorsSpawned = 0;

for (int32 Y = 0; Y < MapRows; ++Y)
{
	for (int32 X = 0; X < MapCols; ++X)
	{
		int32 TileType = Tiles[Y * MapCols + X];
		FVector TilePos(float64(X) * TileSizeCm, float64(Y) * TileSizeCm, 0.0);

		if (TileType > 0)
		{
			AStaticMeshActor Floor = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), TilePos + FVector(0.0, 0.0, -15.0), FRotator::ZeroRotator));
			if (Floor != nullptr)
			{
				Floor.Modify();
				Floor.SetActorLabel(TileType == 1 ? f"Dungeon_RoomFloor_{X}_{Y}" : f"Dungeon_HallFloor_{X}_{Y}");
				Floor.Tags.Add(n"GreyboxDungeon");
				Floor.SetActorScale3D(FVector(TileSizeCm / 100.0, TileSizeCm / 100.0, 0.3));
				if (Floor.StaticMeshComponent != nullptr && CubeMesh != nullptr)
				{
					Floor.StaticMeshComponent.SetStaticMesh(CubeMesh);
				}
				FloorActorsSpawned += 1;
			}
		}
		else
		{
			// Spawn wall block only if adjacent to at least one carved floor tile
			bool bTouchesFloor = false;
			if (X > 0 && Tiles[Y * MapCols + (X - 1)] > 0) bTouchesFloor = true;
			if (X + 1 < MapCols && Tiles[Y * MapCols + (X + 1)] > 0) bTouchesFloor = true;
			if (Y > 0 && Tiles[(Y - 1) * MapCols + X] > 0) bTouchesFloor = true;
			if (Y + 1 < MapRows && Tiles[(Y + 1) * MapCols + X] > 0) bTouchesFloor = true;

			if (bTouchesFloor)
			{
				AStaticMeshActor Wall = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), TilePos + FVector(0.0, 0.0, WallHeightCm * 0.5), FRotator::ZeroRotator));
				if (Wall != nullptr)
				{
					Wall.Modify();
					Wall.SetActorLabel(f"Dungeon_WallBlock_{X}_{Y}");
					Wall.Tags.Add(n"GreyboxDungeon");
					Wall.SetActorScale3D(FVector(TileSizeCm / 100.0, TileSizeCm / 100.0, WallHeightCm / 100.0));
					if (Wall.StaticMeshComponent != nullptr && CubeMesh != nullptr)
					{
						Wall.StaticMeshComponent.SetStaticMesh(CubeMesh);
					}
					WallActorsSpawned += 1;
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("roomCount", RoomX.Num());
Report.SetNumberField("hallwayTilesCarved", HallwayTilesCarved);
Report.SetNumberField("floorActorsSpawned", FloorActorsSpawned);
Report.SetNumberField("perimeterWallBlocksSpawned", WallActorsSpawned);

Log(f"Generated dungeon grid with {RoomX.Num()} rooms, {FloorActorsSpawned} floor tiles, and {WallActorsSpawned} perimeter wall blocks.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
