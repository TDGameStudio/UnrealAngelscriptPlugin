/**
 * @version v1
 * @summary Generates an industrial room greybox shell with floor, ceiling, lintels, and opposite doorway cutouts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * generate-industrial-room-shell-with-doorways
 */
/**
 * @begin generate-industrial-room-shell-with-doorways
 * @summary Spawns scaled greybox wall, floor, ceiling, and lintel actors around a room origin while leaving clean doorway openings.
 * @topic CodeMode
 */
FVector RoomOrigin(0.0, 0.0, 0.0);
float64 RoomWidthCm = 1200.0;
float64 RoomLengthCm = 1600.0;
float64 RoomHeightCm = 420.0;
float64 WallThicknessCm = 30.0;
float64 DoorWidthCm = 220.0;
float64 DoorHeightCm = 260.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));
TArray<FVector> Centers;
TArray<FVector> SizesCm;
TArray<FString> Labels;

// Floor and ceiling slabs
Centers.Add(RoomOrigin + FVector(0.0, 0.0, -15.0));
SizesCm.Add(FVector(RoomWidthCm, RoomLengthCm, 30.0));
Labels.Add("RoomShell_Floor");

Centers.Add(RoomOrigin + FVector(0.0, 0.0, RoomHeightCm + 15.0));
SizesCm.Add(FVector(RoomWidthCm, RoomLengthCm, 30.0));
Labels.Add("RoomShell_Ceiling");

// Solid West and East side walls
Centers.Add(RoomOrigin + FVector(-RoomWidthCm * 0.5, 0.0, RoomHeightCm * 0.5));
SizesCm.Add(FVector(WallThicknessCm, RoomLengthCm, RoomHeightCm));
Labels.Add("RoomShell_WallWest");

Centers.Add(RoomOrigin + FVector(RoomWidthCm * 0.5, 0.0, RoomHeightCm * 0.5));
SizesCm.Add(FVector(WallThicknessCm, RoomLengthCm, RoomHeightCm));
Labels.Add("RoomShell_WallEast");

// North and South walls split around centered doorway cutouts plus lintel headers
float64 SideSpanCm = (RoomWidthCm - DoorWidthCm) * 0.5;
float64 SideOffsetX = (DoorWidthCm * 0.5) + (SideSpanCm * 0.5);
float64 LintelHeightCm = RoomHeightCm - DoorHeightCm;
float64 LintelCenterZ = DoorHeightCm + (LintelHeightCm * 0.5);

for (int32 EndIdx = 0; EndIdx < 2; ++EndIdx)
{
	float64 SignY = EndIdx == 0 ? -1.0 : 1.0;
	FString SideTag = EndIdx == 0 ? "South" : "North";
	float64 WallY = SignY * (RoomLengthCm * 0.5);

	Centers.Add(RoomOrigin + FVector(-SideOffsetX, WallY, RoomHeightCm * 0.5));
	SizesCm.Add(FVector(SideSpanCm, WallThicknessCm, RoomHeightCm));
	Labels.Add(f"RoomShell_Wall{SideTag}_Left");

	Centers.Add(RoomOrigin + FVector(SideOffsetX, WallY, RoomHeightCm * 0.5));
	SizesCm.Add(FVector(SideSpanCm, WallThicknessCm, RoomHeightCm));
	Labels.Add(f"RoomShell_Wall{SideTag}_Right");

	Centers.Add(RoomOrigin + FVector(0.0, WallY, LintelCenterZ));
	SizesCm.Add(FVector(DoorWidthCm, WallThicknessCm, LintelHeightCm));
	Labels.Add(f"RoomShell_Lintel{SideTag}");
}

int32 SpawnedCount = 0;
FJsonArray PartsJson;
for (int32 Index = 0; Index < Centers.Num(); ++Index)
{
	AStaticMeshActor Part = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), Centers[Index], FRotator::ZeroRotator));
	if (Part == nullptr)
	{
		continue;
	}

	Part.Modify();
	Part.SetActorLabel(Labels[Index]);
	Part.Tags.Add(n"GreyboxShell");
	Part.SetActorScale3D(SizesCm[Index] / 100.0);

	UStaticMeshComponent MeshComp = Part.StaticMeshComponent;
	if (MeshComp != nullptr && CubeMesh != nullptr)
	{
		MeshComp.SetStaticMesh(CubeMesh);
	}

	FJsonObject Item;
	Item.SetStringField("label", Labels[Index]);
	Item.SetNumberField("sizeX", SizesCm[Index].X);
	Item.SetNumberField("sizeY", SizesCm[Index].Y);
	Item.SetNumberField("sizeZ", SizesCm[Index].Z);
	PartsJson.AddObject(Item);
	SpawnedCount += 1;
}

FJsonObject Report;
Report.SetNumberField("spawnedParts", SpawnedCount);
Report.SetNumberField("doorwayCount", 2);
Report.SetNumberField("doorWidthCm", DoorWidthCm);
Report.SetNumberField("doorHeightCm", DoorHeightCm);
Report.SetArrayField("parts", PartsJson);

Log(f"Generated industrial room greybox shell with {SpawnedCount} pieces and 2 doorway cutouts.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
