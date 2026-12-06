/**
 * @version v1
 * @summary Arranges a tapered traffic-cone workzone, warning barrier, and floodlight tripod around a hero maintenance vehicle.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:PhysicsQuery
 *
 * arrange-hero-vehicle-and-traffic-cone-workzone
 */
/**
 * @begin arrange-hero-vehicle-and-traffic-cone-workzone
 * @summary Reads the HeroWorkVehicle transform and spawns a ground-snapped approach cone taper, barricade sign, and work floodlight aligned to the lane.
 * @topic CodeMode
 */
TArray<AActor> Vehicles;
GetAllActorsOfClassWithTag(n"HeroWorkVehicle", Vehicles);

FVector VehicleOrigin = (Vehicles.Num() > 0 && Vehicles[0] != nullptr) ? Vehicles[0].GetActorLocation() : FVector(0.0, 0.0, 0.0);
FRotator VehicleRot = (Vehicles.Num() > 0 && Vehicles[0] != nullptr) ? Vehicles[0].GetActorRotation() : FRotator::ZeroRotator;
FVector LaneForward = VehicleRot.RotateVector(FVector::ForwardVector);
FVector LaneRight = VehicleRot.RotateVector(FVector::RightVector);

UStaticMesh ConeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cone.Cone"));
UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

int32 TaperConeCount = 6;
int32 PerimeterConeCount = 4;
int32 ConesSpawned = 0;
TArray<AActor> IgnoreActors;

// Approach taper cones guiding traffic smoothly around the vehicle lane
for (int32 CIdx = 0; CIdx < TaperConeCount; ++CIdx)
{
	float64 Frac = float64(CIdx) / float64(TaperConeCount - 1);
	float64 BackDistCm = 920.0 - (Frac * 560.0);
	float64 LateralOffsetCm = -80.0 + (Frac * 280.0);
	FVector ProbeXY = VehicleOrigin - (LaneForward * BackDistCm) + (LaneRight * LateralOffsetCm);

	FHitResult Hit;
	bool bHit = System::LineTraceSingleByChannel(ProbeXY + FVector(0.0, 0.0, 300.0), ProbeXY - FVector(0.0, 0.0, 300.0), ETraceTypeQuery::Visibility, false, IgnoreActors, EDrawDebugTrace::None, Hit, true);
	FVector PlacePos = bHit ? (Hit.Location + FVector(0.0, 0.0, 32.0)) : (ProbeXY + FVector(0.0, 0.0, 32.0));

	AStaticMeshActor Cone = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), PlacePos, VehicleRot));
	if (Cone != nullptr)
	{
		Cone.Modify();
		Cone.SetActorLabel(f"Workzone_TaperCone_{CIdx}");
		Cone.Tags.Add(n"SetDressing");
		Cone.Tags.Add(n"RoadWorkzone");
		Cone.SetActorScale3D(FVector(0.36, 0.36, 0.64));
		if (Cone.StaticMeshComponent != nullptr && ConeMesh != nullptr)
		{
			Cone.StaticMeshComponent.SetStaticMesh(ConeMesh);
		}
		ConesSpawned += 1;
	}
}

// Parallel side buffer cones alongside the vehicle chassis
for (int32 PIdx = 0; PIdx < PerimeterConeCount; ++PIdx)
{
	float64 AlongDist = -220.0 + (float64(PIdx) * 185.0);
	FVector ProbeXY = VehicleOrigin + (LaneForward * AlongDist) + (LaneRight * 210.0);

	FHitResult Hit;
	bool bHit = System::LineTraceSingleByChannel(ProbeXY + FVector(0.0, 0.0, 300.0), ProbeXY - FVector(0.0, 0.0, 300.0), ETraceTypeQuery::Visibility, false, IgnoreActors, EDrawDebugTrace::None, Hit, true);
	FVector PlacePos = bHit ? (Hit.Location + FVector(0.0, 0.0, 32.0)) : (ProbeXY + FVector(0.0, 0.0, 32.0));

	AStaticMeshActor Cone = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), PlacePos, VehicleRot));
	if (Cone != nullptr)
	{
		Cone.Modify();
		Cone.SetActorLabel(f"Workzone_SideCone_{PIdx}");
		Cone.Tags.Add(n"SetDressing");
		Cone.Tags.Add(n"RoadWorkzone");
		Cone.SetActorScale3D(FVector(0.36, 0.36, 0.64));
		if (Cone.StaticMeshComponent != nullptr && ConeMesh != nullptr)
		{
			Cone.StaticMeshComponent.SetStaticMesh(ConeMesh);
		}
		ConesSpawned += 1;
	}
}

// Striped roadblock sawhorse behind the vehicle and elevated work floodlight
FVector SawhorsePos = VehicleOrigin - (LaneForward * 360.0) + FVector(0.0, 0.0, 48.0);
AStaticMeshActor Sawhorse = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), SawhorsePos, VehicleRot));
if (Sawhorse != nullptr)
{
	Sawhorse.Modify();
	Sawhorse.SetActorLabel("Workzone_WarningBarricade");
	Sawhorse.Tags.Add(n"SetDressing");
	Sawhorse.SetActorScale3D(FVector(0.25, 2.2, 0.96));
	if (Sawhorse.StaticMeshComponent != nullptr && CubeMesh != nullptr)
	{
		Sawhorse.StaticMeshComponent.SetStaticMesh(CubeMesh);
	}
}

ASpotLight WorkFlood = Cast<ASpotLight>(Actor::SpawnActor(ASpotLight::StaticClass(), VehicleOrigin + (LaneForward * 380.0) - (LaneRight * 160.0) + FVector(0.0, 0.0, 240.0), FRotator(-32.0, VehicleRot.Yaw + 160.0, 0.0)));
if (WorkFlood != nullptr)
{
	WorkFlood.Modify();
	WorkFlood.SetActorLabel("Workzone_FloodlightTripod");
	WorkFlood.Tags.Add(n"RoadWorkzone");
	if (WorkFlood.SpotLightComponent != nullptr)
	{
		WorkFlood.SpotLightComponent.SetIntensity(8500.0);
		WorkFlood.SpotLightComponent.SetAttenuationRadius(1400.0);
		WorkFlood.SpotLightComponent.SetOuterConeAngle(48.0);
		WorkFlood.SpotLightComponent.SetLightColor(FLinearColor(0.95, 0.98, 1.0, 1.0));
	}
}

FJsonObject Report;
Report.SetNumberField("conesSpawned", ConesSpawned);
Report.SetBoolField("barricadeSpawned", Sawhorse != nullptr);
Report.SetBoolField("workFloodlightSpawned", WorkFlood != nullptr);

Log(f"Arranged roadwork perimeter around hero vehicle with {ConesSpawned} traffic cones, barricade, and work floodlight.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
