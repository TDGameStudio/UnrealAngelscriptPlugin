/**
 * @version v1
 * @summary Arranges a tapered traffic-cone workzone, warning barrier, and floodlight tripod around a hero maintenance vehicle.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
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
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available.");
}

TArray<AActor> Vehicles;
GetAllActorsOfClassWithTag(FName("HeroWorkVehicle"), Vehicles);

FVector VehicleOrigin = (Vehicles.Num() > 0 && Vehicles[0] != nullptr) ? Vehicles[0].GetActorLocation() : FVector(0.0, 0.0, 0.0);
FRotator VehicleRot = (Vehicles.Num() > 0 && Vehicles[0] != nullptr) ? Vehicles[0].GetActorRotation() : FRotator::ZeroRotator;
FVector LaneForward = VehicleRot.RotateVector(FVector::ForwardVector);
FVector LaneRight = VehicleRot.RotateVector(FVector::RightVector);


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
	bool bHit = World.LineTraceSingleByChannel(Hit, ProbeXY + FVector(0.0, 0.0, 300.0), ProbeXY - FVector(0.0, 0.0, 300.0), ECollisionChannel::ECC_Visibility);
	FVector PlacePos = bHit ? (Hit.Location + FVector(0.0, 0.0, 32.0)) : (ProbeXY + FVector(0.0, 0.0, 32.0));

	AStaticMeshActor Cone = SpawnActor(AStaticMeshActor::StaticClass(), PlacePos, VehicleRot);
	if (Cone != nullptr)
	{
		Cone.Modify();
		Cone.Tags.Add(FName(FString::Format("Workzone_TaperCone_{}", CIdx)));
		Cone.Tags.Add(FName("SetDressing"));
		Cone.Tags.Add(FName("RoadWorkzone"));
		Cone.SetActorScale3D(FVector(0.36, 0.36, 0.64));
		ConesSpawned += 1;
	}
}

// Parallel side buffer cones alongside the vehicle chassis
for (int32 PIdx = 0; PIdx < PerimeterConeCount; ++PIdx)
{
	float64 AlongDist = -220.0 + (float64(PIdx) * 185.0);
	FVector ProbeXY = VehicleOrigin + (LaneForward * AlongDist) + (LaneRight * 210.0);

	FHitResult Hit;
	bool bHit = World.LineTraceSingleByChannel(Hit, ProbeXY + FVector(0.0, 0.0, 300.0), ProbeXY - FVector(0.0, 0.0, 300.0), ECollisionChannel::ECC_Visibility);
	FVector PlacePos = bHit ? (Hit.Location + FVector(0.0, 0.0, 32.0)) : (ProbeXY + FVector(0.0, 0.0, 32.0));

	AStaticMeshActor Cone = SpawnActor(AStaticMeshActor::StaticClass(), PlacePos, VehicleRot);
	if (Cone != nullptr)
	{
		Cone.Modify();
		Cone.Tags.Add(FName(FString::Format("Workzone_SideCone_{}", PIdx)));
		Cone.Tags.Add(FName("SetDressing"));
		Cone.Tags.Add(FName("RoadWorkzone"));
		Cone.SetActorScale3D(FVector(0.36, 0.36, 0.64));
		ConesSpawned += 1;
	}
}

// Striped roadblock sawhorse behind the vehicle and elevated work floodlight
FVector SawhorsePos = VehicleOrigin - (LaneForward * 360.0) + FVector(0.0, 0.0, 48.0);
AStaticMeshActor Sawhorse = SpawnActor(AStaticMeshActor::StaticClass(), SawhorsePos, VehicleRot);
if (Sawhorse != nullptr)
{
	Sawhorse.Modify();
	Sawhorse.Tags.Add(FName("Workzone_WarningBarricade"));
	Sawhorse.Tags.Add(FName("SetDressing"));
	Sawhorse.SetActorScale3D(FVector(0.25, 2.2, 0.96));
}

ASpotLight WorkFlood = SpawnActor(ASpotLight::StaticClass(), VehicleOrigin + (LaneForward * 380.0) - (LaneRight * 160.0) + FVector(0.0, 0.0, 240.0), FRotator(-32.0, VehicleRot.Yaw + 160.0, 0.0));
if (WorkFlood != nullptr)
{
	WorkFlood.Modify();
	WorkFlood.Tags.Add(FName("Workzone_FloodlightTripod"));
	WorkFlood.Tags.Add(FName("RoadWorkzone"));
}

FJsonObject Report;
Report.SetNumberField("conesSpawned", ConesSpawned);
Report.SetBoolField("barricadeSpawned", Sawhorse != nullptr);
Report.SetBoolField("workFloodlightSpawned", WorkFlood != nullptr);

UE_LOGFMT(LogAngelscript, Log, "Arranged roadwork perimeter around hero vehicle with {} traffic cones, barricade, and work floodlight.", ConesSpawned);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
