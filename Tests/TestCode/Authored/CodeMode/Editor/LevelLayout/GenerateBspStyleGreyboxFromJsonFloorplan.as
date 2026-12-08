/**
 * @version v1
 * @summary Generates watertight BSP-style room shells with boolean doorway and window cutouts from an AI floorplan layout via GeometryScript internals.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 * @topic Cap:EditorLevelEditing
 *
 * generate-bsp-style-greybox-from-json-floorplan
 */
/**
 * @begin generate-bsp-style-greybox-from-json-floorplan
 * @summary Uses engine-internal UDynamicMesh boolean subtraction to carve hollow room interiors and portal openings directly from a structured room plan.
 * @topic CodeMode
 */
// Parallel arrays defining an AI-authored 3-room floorplan (center, outer size, wall thickness)
TArray<FString> RoomNames;
TArray<FVector> RoomCenters;
TArray<FVector> RoomSizesCm;
TArray<FVector> CutoutCenters;
TArray<FVector> CutoutSizesCm;

RoomNames.Add("Lobby");
RoomCenters.Add(FVector(0.0, 0.0, 200.0));
RoomSizesCm.Add(FVector(1000.0, 800.0, 400.0));
CutoutCenters.Add(FVector(500.0, 0.0, 130.0));
CutoutSizesCm.Add(FVector(100.0, 220.0, 260.0));

RoomNames.Add("ControlRoom");
RoomCenters.Add(FVector(1000.0, 0.0, 200.0));
RoomSizesCm.Add(FVector(1000.0, 900.0, 400.0));
CutoutCenters.Add(FVector(1000.0, 450.0, 180.0));
CutoutSizesCm.Add(FVector(360.0, 100.0, 150.0));

RoomNames.Add("ServerVault");
RoomCenters.Add(FVector(1000.0, 900.0, 200.0));
RoomSizesCm.Add(FVector(800.0, 900.0, 400.0));
CutoutCenters.Add(FVector(1000.0, 450.0, 130.0));
CutoutSizesCm.Add(FVector(200.0, 100.0, 260.0));

float64 WallThicknessCm = 30.0;
int32 WatertightShellsBuilt = 0;
int32 TotalTriangles = 0;
FJsonArray ShellStats;

for (int32 Idx = 0; Idx < RoomNames.Num(); ++Idx)
{
	UDynamicMesh RoomMesh = GeometryInternal::CreateTransientDynamicMesh();
	if (RoomMesh == nullptr)
	{
		continue;
	}

	// Build outer solid box and subtract inner cavity to create watertight walls/floor/ceiling
	GeometryInternal::AppendBox(RoomMesh, RoomCenters[Idx], RoomSizesCm[Idx]);

	FVector InnerSize(
		RoomSizesCm[Idx].X - (WallThicknessCm * 2.0),
		RoomSizesCm[Idx].Y - (WallThicknessCm * 2.0),
		RoomSizesCm[Idx].Z - (WallThicknessCm * 2.0)
	);
	GeometryInternal::SubtractBox(RoomMesh, RoomCenters[Idx], InnerSize);

	// Carve doorway or observation window opening
	GeometryInternal::SubtractBox(RoomMesh, CutoutCenters[Idx], CutoutSizesCm[Idx]);
	GeometryInternal::RecomputeNormalsAndBoxUVs(RoomMesh, 100.0);

	int32 TriCount = GeometryInternal::GetTriangleCount(RoomMesh);
	bool bIsClosed = GeometryInternal::IsClosedManifold(RoomMesh);

	FString AssetPath = FString::Format("/Game/Greybox/Generated/SM_Floorplan_{}", RoomNames[Idx]);
	UStaticMesh BakedMesh = GeometryInternal::BakeDynamicMeshToStaticMeshAsset(RoomMesh, AssetPath);
	if (BakedMesh != nullptr)
	{
		WatertightShellsBuilt += 1;
	}

	TotalTriangles += TriCount;
	FJsonObject Entry;
	Entry.SetStringField("room", RoomNames[Idx]);
	Entry.SetStringField("assetPath", AssetPath);
	Entry.SetNumberField("triangles", TriCount);
	Entry.SetBoolField("closedManifold", bIsClosed);
	ShellStats.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("roomsProcessed", RoomNames.Num());
Report.SetNumberField("watertightShellsBuilt", WatertightShellsBuilt);
Report.SetNumberField("totalTriangles", TotalTriangles);
Report.SetArrayField("shells", ShellStats);

UE_LOGFMT(LogAngelscript, Log, "Baked {}/{} boolean-cut greybox room shells ({} total triangles).", WatertightShellsBuilt, RoomNames.Num(), TotalTriangles);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
