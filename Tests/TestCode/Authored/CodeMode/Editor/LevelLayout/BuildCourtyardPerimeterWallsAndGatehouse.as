/**
 * @version v1
 * @summary Constructs a fortified courtyard perimeter with corner bastions, crenellated parapets, and a recessed south gatehouse.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * build-courtyard-perimeter-walls-and-gatehouse
 */
/**
 * @begin build-courtyard-perimeter-walls-and-gatehouse
 * @summary Spawns four fortified corner bastions, curtain wall sections with merlon battlements, and a twin-tower gatehouse arch along the south perimeter.
 * @topic CodeMode
 */
FVector CourtyardCenter(0.0, 0.0, 0.0);
float64 PerimeterSpanCm = 3000.0;
float64 WallHeightCm = 520.0;
float64 WallThicknessCm = 140.0;
float64 BastionSizeCm = 500.0;
float64 GateWidthCm = 520.0;
float64 GateArchHeightCm = 380.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

int32 BastionCount = 0;
int32 CurtainWallCount = 0;
int32 MerlonCount = 0;
int32 GatehouseParts = 0;

float64 HalfSpan = PerimeterSpanCm * 0.5;

// Four corner bastions rising above curtain walls
for (int32 Corner = 0; Corner < 4; ++Corner)
{
	float64 SignX = (Corner == 0 || Corner == 2) ? -1.0 : 1.0;
	float64 SignY = (Corner == 0 || Corner == 1) ? -1.0 : 1.0;
	FVector BastionPos = CourtyardCenter + FVector(SignX * HalfSpan, SignY * HalfSpan, (WallHeightCm + 140.0) * 0.5);

	AStaticMeshActor Bastion = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), BastionPos, FRotator::ZeroRotator));
	if (Bastion != nullptr)
	{
		Bastion.Modify();
		Bastion.SetActorLabel(f"Courtyard_Bastion_{Corner}");
		Bastion.Tags.Add(n"GreyboxCourtyard");
		Bastion.SetActorScale3D(FVector(BastionSizeCm / 100.0, BastionSizeCm / 100.0, (WallHeightCm + 140.0) / 100.0));
		if (Bastion.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Bastion.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		BastionCount += 1;
	}
}

// Solid North, West, and East curtain walls
float64 ClearCurtainLen = PerimeterSpanCm - BastionSizeCm;
TArray<FVector> CurtainCenters;
TArray<FVector> CurtainScales;
CurtainCenters.Add(CourtyardCenter + FVector(0.0, HalfSpan, WallHeightCm * 0.5));
CurtainScales.Add(FVector(ClearCurtainLen / 100.0, WallThicknessCm / 100.0, WallHeightCm / 100.0));
CurtainCenters.Add(CourtyardCenter + FVector(-HalfSpan, 0.0, WallHeightCm * 0.5));
CurtainScales.Add(FVector(WallThicknessCm / 100.0, ClearCurtainLen / 100.0, WallHeightCm / 100.0));
CurtainCenters.Add(CourtyardCenter + FVector(HalfSpan, 0.0, WallHeightCm * 0.5));
CurtainScales.Add(FVector(WallThicknessCm / 100.0, ClearCurtainLen / 100.0, WallHeightCm / 100.0));

for (int32 WallIdx = 0; WallIdx < CurtainCenters.Num(); ++WallIdx)
{
	AStaticMeshActor Wall = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), CurtainCenters[WallIdx], FRotator::ZeroRotator));
	if (Wall != nullptr)
	{
		Wall.Modify();
		Wall.SetActorLabel(f"Courtyard_CurtainWall_{WallIdx}");
		Wall.Tags.Add(n"GreyboxCourtyard");
		Wall.SetActorScale3D(CurtainScales[WallIdx]);
		if (Wall.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Wall.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		CurtainWallCount += 1;
	}
}

// Merlon battlements along the North curtain wall
int32 MerlonsPerWall = 10;
float64 MerlonStep = ClearCurtainLen / float64(MerlonsPerWall);
for (int32 MIdx = 0; MIdx < MerlonsPerWall; ++MIdx)
{
	float64 XPos = (-ClearCurtainLen * 0.5) + ((float64(MIdx) + 0.5) * MerlonStep);
	FVector MerlonPos = CourtyardCenter + FVector(XPos, HalfSpan + (WallThicknessCm * 0.35), WallHeightCm + 50.0);
	AStaticMeshActor Merlon = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), MerlonPos, FRotator::ZeroRotator));
	if (Merlon != nullptr)
	{
		Merlon.Modify();
		Merlon.SetActorLabel(f"Courtyard_NorthMerlon_{MIdx}");
		Merlon.Tags.Add(n"GreyboxBattlement");
		Merlon.SetActorScale3D(FVector(1.2, 0.45, 1.0));
		if (Merlon.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Merlon.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		MerlonCount += 1;
	}
}

// South facade split around twin gatehouse towers and overhead portcullis lintel
float64 SouthWingLen = (ClearCurtainLen - GateWidthCm) * 0.5;
float64 SouthWingCenterX = (GateWidthCm * 0.5) + (SouthWingLen * 0.5);
for (int32 Side = 0; Side < 2; ++Side)
{
	float64 SignX = Side == 0 ? -1.0 : 1.0;
	AStaticMeshActor Wing = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), CourtyardCenter + FVector(SignX * SouthWingCenterX, -HalfSpan, WallHeightCm * 0.5), FRotator::ZeroRotator));
	if (Wing != nullptr)
	{
		Wing.Modify();
		Wing.SetActorLabel(f"Courtyard_SouthWing_{Side}");
		Wing.Tags.Add(n"GreyboxCourtyard");
		Wing.SetActorScale3D(FVector(SouthWingLen / 100.0, WallThicknessCm / 100.0, WallHeightCm / 100.0));
		if (Wing.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Wing.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		CurtainWallCount += 1;
	}

	AStaticMeshActor GateTower = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), CourtyardCenter + FVector(SignX * (GateWidthCm * 0.5 + 160.0), -HalfSpan - 80.0, (WallHeightCm + 220.0) * 0.5), FRotator::ZeroRotator));
	if (GateTower != nullptr)
	{
		GateTower.Modify();
		GateTower.SetActorLabel(f"Courtyard_GatehouseTower_{Side}");
		GateTower.Tags.Add(n"GreyboxGatehouse");
		GateTower.SetActorScale3D(FVector(3.2, 3.6, (WallHeightCm + 220.0) / 100.0));
		if (GateTower.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			GateTower.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		GatehouseParts += 1;
	}
}

float64 LintelHeight = (WallHeightCm + 120.0) - GateArchHeightCm;
AStaticMeshActor GateLintel = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), CourtyardCenter + FVector(0.0, -HalfSpan - 40.0, GateArchHeightCm + LintelHeight * 0.5), FRotator::ZeroRotator));
if (GateLintel != nullptr)
{
	GateLintel.Modify();
	GateLintel.SetActorLabel("Courtyard_GatehouseLintel");
	GateLintel.Tags.Add(n"GreyboxGatehouse");
	GateLintel.SetActorScale3D(FVector(GateWidthCm / 100.0, 2.8, LintelHeight / 100.0));
	if (GateLintel.StaticMeshComponent != nullptr && CubeMesh != nullptr)
	{
		GateLintel.StaticMeshComponent.SetStaticMesh(CubeMesh);
	}
	GatehouseParts += 1;
}

FJsonObject Report;
Report.SetNumberField("bastionCount", BastionCount);
Report.SetNumberField("curtainWallCount", CurtainWallCount);
Report.SetNumberField("merlonCount", MerlonCount);
Report.SetNumberField("gatehouseParts", GatehouseParts);
Report.SetNumberField("gateOpeningWidthCm", GateWidthCm);

Log(f"Constructed courtyard perimeter: {BastionCount} bastions, {CurtainWallCount} curtain walls, {MerlonCount} merlons, and {GatehouseParts} gatehouse pieces.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
