/**
 * @version v1
 * @summary Generates a rooftop helipad deck with perimeter safety beacons, stairwell bulkhead, and clustered HVAC mechanical units.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * generate-rooftop-helipad-and-hvac-blockout
 */
/**
 * @begin generate-rooftop-helipad-and-hvac-blockout
 * @summary Populates a rooftop slab with a raised circular helipad, radial perimeter lights, access stairwell structure, and HVAC chiller bank.
 * @topic CodeMode
 */
FVector RoofOrigin(0.0, 0.0, 1800.0);
float64 RoofSpanXCm = 2600.0;
float64 RoofSpanYCm = 2200.0;
float64 HelipadDiameterCm = 1100.0;
float64 HelipadElevationCm = 85.0;
int32 PerimeterBeaconCount = 8;


int32 StructuralParts = 0;
int32 HvacUnits = 0;
int32 BeaconsSpawned = 0;

// Rooftop main deck slab
AStaticMeshActor RoofDeck = SpawnActor(AStaticMeshActor::StaticClass(), RoofOrigin + FVector(0.0, 0.0, -20.0), FRotator::ZeroRotator);
if (RoofDeck != nullptr)
{
	RoofDeck.Modify();
	RoofDeck.Tags.Add(FName("Rooftop_MainSlab"));
	RoofDeck.Tags.Add(FName("GreyboxRooftop"));
	RoofDeck.SetActorScale3D(FVector(RoofSpanXCm / 100.0, RoofSpanYCm / 100.0, 0.4));
	StructuralParts += 1;
}

// Elevated circular helipad deck shifted to the East half of the roof
FVector HelipadCenter = RoofOrigin + FVector(380.0, 0.0, HelipadElevationCm);
AStaticMeshActor Helipad = SpawnActor(AStaticMeshActor::StaticClass(), HelipadCenter, FRotator::ZeroRotator);
if (Helipad != nullptr)
{
	Helipad.Modify();
	Helipad.Tags.Add(FName("Rooftop_HelipadDeck"));
	Helipad.Tags.Add(FName("GreyboxHelipad"));
	Helipad.SetActorScale3D(FVector(HelipadDiameterCm / 100.0, HelipadDiameterCm / 100.0, 0.25));
	StructuralParts += 1;
}

// Perimeter warning beacons around helipad rim
float64 BeaconRadius = (HelipadDiameterCm * 0.5) + 25.0;
for (int32 BIdx = 0; BIdx < PerimeterBeaconCount; ++BIdx)
{
	float64 AngleRad = FMath::DegreesToRadians((360.0 / float64(PerimeterBeaconCount)) * float64(BIdx));
	FVector BeaconPos = HelipadCenter + FVector(FMath::Cos(AngleRad) * BeaconRadius, FMath::Sin(AngleRad) * BeaconRadius, 22.0);

	APointLight BeaconLight = SpawnActor(APointLight::StaticClass(), BeaconPos, FRotator::ZeroRotator);
	if (BeaconLight != nullptr)
	{
		BeaconLight.Modify();
		BeaconLight.Tags.Add(FName(FString::Format("Rooftop_HelipadBeacon_{}", BIdx)));
		BeaconLight.Tags.Add(FName("GreyboxHelipad"));
		BeaconsSpawned += 1;
	}
}

// Stairwell access bulkhead on the West side
AStaticMeshActor Bulkhead = SpawnActor(AStaticMeshActor::StaticClass(), RoofOrigin + FVector(-820.0, -520.0, 170.0), FRotator::ZeroRotator);
if (Bulkhead != nullptr)
{
	Bulkhead.Modify();
	Bulkhead.Tags.Add(FName("Rooftop_StairwellBulkhead"));
	Bulkhead.Tags.Add(FName("GreyboxRooftop"));
	Bulkhead.SetActorScale3D(FVector(4.4, 3.6, 3.4));
	StructuralParts += 1;
}

// Clustered HVAC chiller units and horizontal duct trunks
for (int32 UnitIdx = 0; UnitIdx < 4; ++UnitIdx)
{
	FVector UnitPos = RoofOrigin + FVector(-820.0, 180.0 + (float64(UnitIdx) * 210.0), 80.0);
	AStaticMeshActor Chiller = SpawnActor(AStaticMeshActor::StaticClass(), UnitPos, FRotator::ZeroRotator);
	if (Chiller != nullptr)
	{
		Chiller.Modify();
		Chiller.Tags.Add(FName(FString::Format("Rooftop_HvacChiller_{}", UnitIdx)));
		Chiller.Tags.Add(FName("GreyboxHvac"));
		Chiller.SetActorScale3D(FVector(2.2, 1.5, 1.6));
		HvacUnits += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("structuralParts", StructuralParts);
Report.SetNumberField("hvacUnitsSpawned", HvacUnits);
Report.SetNumberField("helipadBeaconsSpawned", BeaconsSpawned);
Report.SetNumberField("helipadDiameterCm", HelipadDiameterCm);

UE_LOGFMT(LogAngelscript, Log, "Generated rooftop blockout with helipad ({} beacons), bulkhead, and {} HVAC chillers.", BeaconsSpawned, HvacUnits);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
