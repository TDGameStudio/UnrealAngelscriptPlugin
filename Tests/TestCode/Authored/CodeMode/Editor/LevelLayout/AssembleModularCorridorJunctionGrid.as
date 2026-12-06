/**
 * @version v1
 * @summary Assembles a modular corridor network with straight runs, L-turns, T-junctions, and X-crossroads from a flat cell grid.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * assemble-modular-corridor-junction-grid
 */
/**
 * @begin assemble-modular-corridor-junction-grid
 * @summary Evaluates neighbor connectivity on a 5x5 corridor grid and spawns floor, ceiling, and closed-edge walls only where adjacent cells are solid.
 * @topic CodeMode
 */
int32 GridWidth = 5;
int32 GridHeight = 5;
float64 CellSizeCm = 400.0;
float64 CorridorHeightCm = 320.0;
float64 WallThicknessCm = 24.0;

// Flat occupancy grid: 1 = open corridor cell, 0 = solid void
TArray<int32> Cells;
Cells.Add(0); Cells.Add(0); Cells.Add(1); Cells.Add(0); Cells.Add(0);
Cells.Add(1); Cells.Add(1); Cells.Add(1); Cells.Add(1); Cells.Add(0);
Cells.Add(0); Cells.Add(0); Cells.Add(1); Cells.Add(1); Cells.Add(1);
Cells.Add(0); Cells.Add(1); Cells.Add(1); Cells.Add(0); Cells.Add(1);
Cells.Add(0); Cells.Add(1); Cells.Add(0); Cells.Add(0); Cells.Add(1);

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

int32 StraightCount = 0;
int32 LTurnCount = 0;
int32 TJunctionCount = 0;
int32 XCrossCount = 0;
int32 DeadEndCount = 0;
int32 SpawnedWallSegments = 0;

for (int32 Row = 0; Row < GridHeight; ++Row)
{
	for (int32 Col = 0; Col < GridWidth; ++Col)
	{
		if (Cells[Row * GridWidth + Col] == 0)
		{
			continue;
		}

		bool bOpenNorth = (Row > 0) && (Cells[(Row - 1) * GridWidth + Col] == 1);
		bool bOpenSouth = (Row + 1 < GridHeight) && (Cells[(Row + 1) * GridWidth + Col] == 1);
		bool bOpenWest = (Col > 0) && (Cells[Row * GridWidth + (Col - 1)] == 1);
		bool bOpenEast = (Col + 1 < GridWidth) && (Cells[Row * GridWidth + (Col + 1)] == 1);

		int32 OpenEdges = (bOpenNorth ? 1 : 0) + (bOpenSouth ? 1 : 0) + (bOpenWest ? 1 : 0) + (bOpenEast ? 1 : 0);
		FString JunctionType = "DeadEnd";
		if (OpenEdges == 4)
		{
			JunctionType = "XCross";
			XCrossCount += 1;
		}
		else if (OpenEdges == 3)
		{
			JunctionType = "TJunction";
			TJunctionCount += 1;
		}
		else if (OpenEdges == 2)
		{
			if ((bOpenNorth && bOpenSouth) || (bOpenWest && bOpenEast))
			{
				JunctionType = "Straight";
				StraightCount += 1;
			}
			else
			{
				JunctionType = "LTurn";
				LTurnCount += 1;
			}
		}
		else
		{
			DeadEndCount += 1;
		}

		FVector CellCenter(float64(Col) * CellSizeCm, float64(Row) * CellSizeCm, 0.0);

		// Spawn floor and ceiling tiles for this corridor cell
		AStaticMeshActor FloorTile = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), CellCenter + FVector(0.0, 0.0, -10.0), FRotator::ZeroRotator));
		if (FloorTile != nullptr)
		{
			FloorTile.Modify();
			FloorTile.SetActorLabel(f"Corridor_{Col}_{Row}_{JunctionType}_Floor");
			FloorTile.Tags.Add(n"GreyboxCorridor");
			FloorTile.SetActorScale3D(FVector(CellSizeCm / 100.0, CellSizeCm / 100.0, 0.2));
			if (FloorTile.StaticMeshComponent != nullptr && CubeMesh != nullptr)
			{
				FloorTile.StaticMeshComponent.SetStaticMesh(CubeMesh);
			}
		}

		AStaticMeshActor CeilTile = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), CellCenter + FVector(0.0, 0.0, CorridorHeightCm + 10.0), FRotator::ZeroRotator));
		if (CeilTile != nullptr)
		{
			CeilTile.Modify();
			CeilTile.SetActorLabel(f"Corridor_{Col}_{Row}_{JunctionType}_Ceiling");
			CeilTile.Tags.Add(n"GreyboxCorridor");
			CeilTile.SetActorScale3D(FVector(CellSizeCm / 100.0, CellSizeCm / 100.0, 0.2));
			if (CeilTile.StaticMeshComponent != nullptr && CubeMesh != nullptr)
			{
				CeilTile.StaticMeshComponent.SetStaticMesh(CubeMesh);
			}
		}

		// Spawn walls on closed cardinal sides
		TArray<bool> ClosedFlags;
		ClosedFlags.Add(!bOpenNorth);
		ClosedFlags.Add(!bOpenSouth);
		ClosedFlags.Add(!bOpenWest);
		ClosedFlags.Add(!bOpenEast);

		TArray<FVector> EdgeOffsets;
		EdgeOffsets.Add(FVector(0.0, -CellSizeCm * 0.5, CorridorHeightCm * 0.5));
		EdgeOffsets.Add(FVector(0.0, CellSizeCm * 0.5, CorridorHeightCm * 0.5));
		EdgeOffsets.Add(FVector(-CellSizeCm * 0.5, 0.0, CorridorHeightCm * 0.5));
		EdgeOffsets.Add(FVector(CellSizeCm * 0.5, 0.0, CorridorHeightCm * 0.5));

		TArray<FVector> EdgeScales;
		EdgeScales.Add(FVector(CellSizeCm / 100.0, WallThicknessCm / 100.0, CorridorHeightCm / 100.0));
		EdgeScales.Add(FVector(CellSizeCm / 100.0, WallThicknessCm / 100.0, CorridorHeightCm / 100.0));
		EdgeScales.Add(FVector(WallThicknessCm / 100.0, CellSizeCm / 100.0, CorridorHeightCm / 100.0));
		EdgeScales.Add(FVector(WallThicknessCm / 100.0, CellSizeCm / 100.0, CorridorHeightCm / 100.0));

		for (int32 DirIdx = 0; DirIdx < 4; ++DirIdx)
		{
			if (!ClosedFlags[DirIdx])
			{
				continue;
			}
			AStaticMeshActor Wall = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), CellCenter + EdgeOffsets[DirIdx], FRotator::ZeroRotator));
			if (Wall != nullptr)
			{
				Wall.Modify();
				Wall.SetActorLabel(f"Corridor_{Col}_{Row}_Wall_{DirIdx}");
				Wall.Tags.Add(n"GreyboxCorridor");
				Wall.SetActorScale3D(EdgeScales[DirIdx]);
				if (Wall.StaticMeshComponent != nullptr && CubeMesh != nullptr)
				{
					Wall.StaticMeshComponent.SetStaticMesh(CubeMesh);
				}
				SpawnedWallSegments += 1;
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("straightModules", StraightCount);
Report.SetNumberField("lTurnModules", LTurnCount);
Report.SetNumberField("tJunctionModules", TJunctionCount);
Report.SetNumberField("xCrossModules", XCrossCount);
Report.SetNumberField("deadEndModules", DeadEndCount);
Report.SetNumberField("spawnedWallSegments", SpawnedWallSegments);

Log(f"Assembled corridor grid: {StraightCount} straight, {LTurnCount} L-turn, {TJunctionCount} T-junction, {XCrossCount} X-cross, {SpawnedWallSegments} wall panels.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
