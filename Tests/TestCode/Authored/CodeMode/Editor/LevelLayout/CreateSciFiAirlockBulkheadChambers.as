/**
 * @version v1
 * @summary Builds an octagonal sci-fi airlock chamber flanked by dual bulkhead frames, decompression console alcove, and beacon mounts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * create-sci-fi-airlock-bulkhead-chambers
 */
/**
 * @begin create-sci-fi-airlock-bulkhead-chambers
 * @summary Constructs an eight-sided pressurized airlock ring with open entry/exit bulkhead portals, overhead cycling lights, and a side control console.
 * @topic CodeMode
 */
FVector AirlockCenter(0.0, 0.0, 0.0);
float64 ChamberRadiusCm = 360.0;
float64 ChamberHeightCm = 320.0;
float64 WallThicknessCm = 35.0;
int32 OctagonSides = 8;


int32 WallPanelsSpawned = 0;
int32 BulkheadPartsSpawned = 0;

// Floor and ceiling octagonal discs
for (int32 Cap = 0; Cap < 2; ++Cap)
{
	float64 CapZ = Cap == 0 ? -15.0 : (ChamberHeightCm + 15.0);
	AStaticMeshActor Disc = SpawnActor(AStaticMeshActor::StaticClass(), AirlockCenter + FVector(0.0, 0.0, CapZ), FRotator::ZeroRotator);
	if (Disc != nullptr)
	{
		Disc.Modify();
		Disc.Tags.Add(FName(Cap == 0 ? "Airlock_FloorDisc" : "Airlock_CeilingDisc"));
		Disc.Tags.Add(FName("GreyboxAirlock"));
		Disc.SetActorScale3D(FVector((ChamberRadiusCm * 2.15) / 100.0, (ChamberRadiusCm * 2.15) / 100.0, 0.3));
	}
}

// 8 perimeter facets: leave facet 0 (+X) and facet 4 (-X) open as pressurized bulkhead portals
float64 StepDeg = 360.0 / float64(OctagonSides);
float64 FacetWidthCm = 2.0 * ChamberRadiusCm * FMath::Tan(FMath::DegreesToRadians(StepDeg * 0.5));

for (int32 SideIdx = 0; SideIdx < OctagonSides; ++SideIdx)
{
	float64 AngleDeg = float64(SideIdx) * StepDeg;
	float64 AngleRad = FMath::DegreesToRadians(AngleDeg);
	FVector Dir(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0);

	if (SideIdx == 0 || SideIdx == 4)
	{
		// Bulkhead portal header and side jamb frames
		FVector HeaderPos = AirlockCenter + (Dir * ChamberRadiusCm) + FVector(0.0, 0.0, ChamberHeightCm - 35.0);
		AStaticMeshActor Header = SpawnActor(AStaticMeshActor::StaticClass(), HeaderPos, FRotator(0.0, AngleDeg, 0.0));
		if (Header != nullptr)
		{
			Header.Modify();
			Header.Tags.Add(FName(FString::Format("Airlock_BulkheadHeader_{}", SideIdx)));
			Header.Tags.Add(FName("GreyboxAirlock"));
			Header.SetActorScale3D(FVector(0.65, FacetWidthCm / 100.0, 0.7));
			BulkheadPartsSpawned += 1;
		}
		continue;
	}

	FVector WallPos = AirlockCenter + (Dir * ChamberRadiusCm) + FVector(0.0, 0.0, ChamberHeightCm * 0.5);
	AStaticMeshActor Wall = SpawnActor(AStaticMeshActor::StaticClass(), WallPos, FRotator(0.0, AngleDeg, 0.0));
	if (Wall != nullptr)
	{
		Wall.Modify();
		Wall.Tags.Add(FName(FString::Format("Airlock_FacetWall_{}", SideIdx)));
		Wall.Tags.Add(FName("GreyboxAirlock"));
		Wall.SetActorScale3D(FVector(WallThicknessCm / 100.0, FacetWidthCm / 100.0, ChamberHeightCm / 100.0));
		WallPanelsSpawned += 1;
	}
}

// Decompression control console and amber overhead cycling beacon
AStaticMeshActor Console = SpawnActor(AStaticMeshActor::StaticClass(), AirlockCenter + FVector(0.0, ChamberRadiusCm - 65.0, 60.0), FRotator::ZeroRotator);
if (Console != nullptr)
{
	Console.Modify();
	Console.Tags.Add(FName("Airlock_DecompressionConsole"));
	Console.Tags.Add(FName("GreyboxAirlock"));
	Console.SetActorScale3D(FVector(1.4, 0.7, 1.2));
}

APointLight Beacon = SpawnActor(APointLight::StaticClass(), AirlockCenter + FVector(0.0, 0.0, ChamberHeightCm - 30.0), FRotator::ZeroRotator);
if (Beacon != nullptr)
{
	Beacon.Modify();
	Beacon.Tags.Add(FName("Airlock_CycleWarningBeacon"));
	Beacon.Tags.Add(FName("GreyboxAirlock"));
}

FJsonObject Report;
Report.SetNumberField("chamberRadiusCm", ChamberRadiusCm);
Report.SetNumberField("wallPanelsSpawned", WallPanelsSpawned);
Report.SetNumberField("bulkheadPortals", BulkheadPartsSpawned);
Report.SetBoolField("consoleSpawned", Console != nullptr);
Report.SetBoolField("beaconSpawned", Beacon != nullptr);

UE_LOGFMT(LogAngelscript, Log, "Constructed octagonal sci-fi airlock chamber with {} wall facets and {} bulkhead portals.", WallPanelsSpawned, BulkheadPartsSpawned);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
