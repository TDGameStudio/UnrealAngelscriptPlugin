/**
 * @version v1
 * @summary Traces room interior walls and mounts modular pipes, electrical conduits, and junction panels flush to wall normals.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:PhysicsQuery
 *
 * dress-wall-perimeter-with-pipes-conduits-and-panels
 */
/**
 * @begin dress-wall-perimeter-with-pipes-conduits-and-panels
 * @summary Casts radial horizontal traces from a room center probe to detect surrounding walls and mounts aligned conduit pipes and control boxes flush to each hit normal.
 * @topic CodeMode
 */
TArray<AActor> RoomProbes;
GetAllActorsOfClassWithTag(n"InteriorRoomProbe", RoomProbes);
FVector ProbeOrigin = (RoomProbes.Num() > 0 && RoomProbes[0] != nullptr) ? RoomProbes[0].GetActorLocation() : FVector(0.0, 0.0, 150.0);

float64 MaxWallProbeDistCm = 1400.0;
int32 RayCount = 12;
float64 ConduitMountZOffsetCm = 75.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));
UStaticMesh CylinderMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cylinder.Cylinder"));

TArray<AActor> IgnoreActors;
int32 WallsDetected = 0;
int32 PanelsMounted = 0;
int32 ConduitsMounted = 0;
FJsonArray MountedItems;

for (int32 RIdx = 0; RIdx < RayCount; ++RIdx)
{
	float64 AngleDeg = float64(RIdx) * (360.0 / float64(RayCount));
	float64 AngleRad = Math::DegreesToRadians(AngleDeg);
	FVector Dir(Math::Cos(AngleRad), Math::Sin(AngleRad), 0.0);
	FVector TraceEnd = ProbeOrigin + (Dir * MaxWallProbeDistCm);

	FHitResult Hit;
	bool bHitWall = System::LineTraceSingleByChannel(ProbeOrigin, TraceEnd, ETraceTypeQuery::Visibility, false, IgnoreActors, EDrawDebugTrace::None, Hit, true);
	if (!bHitWall)
	{
		continue;
	}

	// Ensure surface is nearly vertical (wall, not floor/ceiling)
	if (Math::Abs(Hit.ImpactNormal.Z) > 0.25)
	{
		continue;
	}

	WallsDetected += 1;
	FVector WallNormal = Hit.ImpactNormal.GetSafeNormal();
	float64 WallYawDeg = Math::RadiansToDegrees(Math::Atan2(WallNormal.Y, WallNormal.X));
	FRotator FlushRot(0.0, WallYawDeg, 0.0);

	// Alternate mounting electrical junction panels and vertical pipe risers
	if (RIdx % 2 == 0)
	{
		FVector PanelPos = Hit.Location + (WallNormal * 12.0);
		AStaticMeshActor Panel = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), PanelPos, FlushRot));
		if (Panel != nullptr)
		{
			Panel.Modify();
			Panel.SetActorLabel(f"WallDressing_JunctionPanel_{RIdx}");
			Panel.Tags.Add(n"SetDressing");
			Panel.Tags.Add(n"WallConduit");
			Panel.SetActorScale3D(FVector(0.22, 0.65, 0.95));
			if (Panel.StaticMeshComponent != nullptr && CubeMesh != nullptr)
			{
				Panel.StaticMeshComponent.SetStaticMesh(CubeMesh);
			}
			PanelsMounted += 1;

			FJsonObject Item;
			Item.SetStringField("type", "JunctionPanel");
			Item.SetNumberField("wallYawDeg", WallYawDeg);
			MountedItems.AddObject(Item);
		}
	}
	else
	{
		FVector PipePos = Hit.Location + (WallNormal * 10.0) + FVector(0.0, 0.0, ConduitMountZOffsetCm);
		AStaticMeshActor Pipe = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), PipePos, FRotator(0.0, WallYawDeg + 90.0, 90.0)));
		if (Pipe != nullptr)
		{
			Pipe.Modify();
			Pipe.SetActorLabel(f"WallDressing_ConduitRun_{RIdx}");
			Pipe.Tags.Add(n"SetDressing");
			Pipe.Tags.Add(n"WallConduit");
			Pipe.SetActorScale3D(FVector(0.14, 0.14, 2.2));
			if (Pipe.StaticMeshComponent != nullptr && CylinderMesh != nullptr)
			{
				Pipe.StaticMeshComponent.SetStaticMesh(CylinderMesh);
			}
			ConduitsMounted += 1;

			FJsonObject Item;
			Item.SetStringField("type", "ConduitPipe");
			Item.SetNumberField("wallYawDeg", WallYawDeg);
			MountedItems.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("raysCast", RayCount);
Report.SetNumberField("verticalWallsDetected", WallsDetected);
Report.SetNumberField("panelsMounted", PanelsMounted);
Report.SetNumberField("conduitsMounted", ConduitsMounted);
Report.SetArrayField("mountedProps", MountedItems);

Log(f"Mounted {PanelsMounted} junction panels and {ConduitsMounted} conduit pipes across {WallsDetected} detected wall surfaces.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
