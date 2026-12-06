/**
 * @version v1
 * @summary Builds an octagonal sci-fi airlock chamber flanked by dual bulkhead frames, decompression console alcove, and beacon mounts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * build-modular-scifi-airlock-and-bulkhead-chambers
 */
/**
 * @begin build-modular-scifi-airlock-and-bulkhead-chambers
 * @summary Constructs an eight-sided pressurized airlock ring with open entry/exit bulkhead portals, overhead cycling lights, and a side control console.
 * @topic CodeMode
 */
FVector AirlockCenter(0.0, 0.0, 0.0);
float64 ChamberRadiusCm = 360.0;
float64 ChamberHeightCm = 320.0;
float64 WallThicknessCm = 35.0;
int32 OctagonSides = 8;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));
UStaticMesh CylinderMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cylinder.Cylinder"));

int32 WallPanelsSpawned = 0;
int32 BulkheadPartsSpawned = 0;

// Floor and ceiling octagonal discs
for (int32 Cap = 0; Cap < 2; ++Cap)
{
	float64 CapZ = Cap == 0 ? -15.0 : (ChamberHeightCm + 15.0);
	AStaticMeshActor Disc = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), AirlockCenter + FVector(0.0, 0.0, CapZ), FRotator::ZeroRotator));
	if (Disc != nullptr)
	{
		Disc.Modify();
		Disc.SetActorLabel(Cap == 0 ? "Airlock_FloorDisc" : "Airlock_CeilingDisc");
		Disc.Tags.Add(n"GreyboxAirlock");
		Disc.SetActorScale3D(FVector((ChamberRadiusCm * 2.15) / 100.0, (ChamberRadiusCm * 2.15) / 100.0, 0.3));
		if (Disc.StaticMeshComponent != nullptr && CylinderMesh != nullptr)
		{
			Disc.StaticMeshComponent.SetStaticMesh(CylinderMesh);
		}
	}
}

// 8 perimeter facets: leave facet 0 (+X) and facet 4 (-X) open as pressurized bulkhead portals
float64 StepDeg = 360.0 / float64(OctagonSides);
float64 FacetWidthCm = 2.0 * ChamberRadiusCm * Math::Tan(Math::DegreesToRadians(StepDeg * 0.5));

for (int32 SideIdx = 0; SideIdx < OctagonSides; ++SideIdx)
{
	float64 AngleDeg = float64(SideIdx) * StepDeg;
	float64 AngleRad = Math::DegreesToRadians(AngleDeg);
	FVector Dir(Math::Cos(AngleRad), Math::Sin(AngleRad), 0.0);

	if (SideIdx == 0 || SideIdx == 4)
	{
		// Bulkhead portal header and side jamb frames
		FVector HeaderPos = AirlockCenter + (Dir * ChamberRadiusCm) + FVector(0.0, 0.0, ChamberHeightCm - 35.0);
		AStaticMeshActor Header = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), HeaderPos, FRotator(0.0, AngleDeg, 0.0)));
		if (Header != nullptr)
		{
			Header.Modify();
			Header.SetActorLabel(f"Airlock_BulkheadHeader_{SideIdx}");
			Header.Tags.Add(n"GreyboxAirlock");
			Header.SetActorScale3D(FVector(0.65, FacetWidthCm / 100.0, 0.7));
			if (Header.StaticMeshComponent != nullptr && CubeMesh != nullptr)
			{
				Header.StaticMeshComponent.SetStaticMesh(CubeMesh);
			}
			BulkheadPartsSpawned += 1;
		}
		continue;
	}

	FVector WallPos = AirlockCenter + (Dir * ChamberRadiusCm) + FVector(0.0, 0.0, ChamberHeightCm * 0.5);
	AStaticMeshActor Wall = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), WallPos, FRotator(0.0, AngleDeg, 0.0)));
	if (Wall != nullptr)
	{
		Wall.Modify();
		Wall.SetActorLabel(f"Airlock_FacetWall_{SideIdx}");
		Wall.Tags.Add(n"GreyboxAirlock");
		Wall.SetActorScale3D(FVector(WallThicknessCm / 100.0, FacetWidthCm / 100.0, ChamberHeightCm / 100.0));
		if (Wall.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Wall.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		WallPanelsSpawned += 1;
	}
}

// Decompression control console and amber overhead cycling beacon
AStaticMeshActor Console = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), AirlockCenter + FVector(0.0, ChamberRadiusCm - 65.0, 60.0), FRotator::ZeroRotator));
if (Console != nullptr)
{
	Console.Modify();
	Console.SetActorLabel("Airlock_DecompressionConsole");
	Console.Tags.Add(n"GreyboxAirlock");
	Console.SetActorScale3D(FVector(1.4, 0.7, 1.2));
	if (Console.StaticMeshComponent != nullptr && CubeMesh != nullptr)
	{
		Console.StaticMeshComponent.SetStaticMesh(CubeMesh);
	}
}

APointLight Beacon = Cast<APointLight>(Actor::SpawnActor(APointLight::StaticClass(), AirlockCenter + FVector(0.0, 0.0, ChamberHeightCm - 30.0), FRotator::ZeroRotator));
if (Beacon != nullptr)
{
	Beacon.Modify();
	Beacon.SetActorLabel("Airlock_CycleWarningBeacon");
	Beacon.Tags.Add(n"GreyboxAirlock");
	if (Beacon.PointLightComponent != nullptr)
	{
		Beacon.PointLightComponent.SetIntensity(1800.0);
		Beacon.PointLightComponent.SetAttenuationRadius(650.0);
		Beacon.PointLightComponent.SetLightColor(FLinearColor(1.0, 0.55, 0.12, 1.0));
	}
}

FJsonObject Report;
Report.SetNumberField("chamberRadiusCm", ChamberRadiusCm);
Report.SetNumberField("wallPanelsSpawned", WallPanelsSpawned);
Report.SetNumberField("bulkheadPortals", BulkheadPartsSpawned);
Report.SetBoolField("consoleSpawned", Console != nullptr);
Report.SetBoolField("beaconSpawned", Beacon != nullptr);

Log(f"Constructed octagonal sci-fi airlock chamber with {WallPanelsSpawned} wall facets and {BulkheadPartsSpawned} bulkhead portals.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
