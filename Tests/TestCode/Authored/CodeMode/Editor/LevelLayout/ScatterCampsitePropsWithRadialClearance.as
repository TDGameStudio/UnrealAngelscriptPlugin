/**
 * @version v1
 * @summary Scatters campsite props in concentric clearance rings around a firepit anchor with terrain-normal snapping.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:PhysicsQuery
 *
 * scatter-campsite-props-with-radial-clearance
 */
/**
 * @begin scatter-campsite-props-with-radial-clearance
 * @summary Places log seating around an inner firepit ring and pitched tents plus supply crates on an outer clearance ring snapped to ground traces.
 * @topic CodeMode
 */
TArray<AActor> FirepitAnchors;
GetAllActorsOfClassWithTag(n"CampsiteFirepit", FirepitAnchors);
FVector CampCenter = (FirepitAnchors.Num() > 0 && FirepitAnchors[0] != nullptr) ? FirepitAnchors[0].GetActorLocation() : FVector(0.0, 0.0, 0.0);

float64 InnerLogRingRadiusCm = 240.0;
float64 OuterTentRingRadiusCm = 620.0;
int32 LogBenchCount = 3;
int32 TentCount = 3;
int32 SupplyPackCount = 4;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));
UStaticMesh CylinderMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cylinder.Cylinder"));
UStaticMesh ConeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cone.Cone"));

TArray<AActor> IgnoreActors;
int32 PropsSpawned = 0;
int32 GroundSnappedCount = 0;

// Inner ring: sitting logs tangential to firepit
for (int32 LIdx = 0; LIdx < LogBenchCount; ++LIdx)
{
	float64 AngleDeg = (float64(LIdx) * 115.0) + 20.0;
	float64 AngleRad = Math::DegreesToRadians(AngleDeg);
	FVector ProbeXY = CampCenter + FVector(Math::Cos(AngleRad) * InnerLogRingRadiusCm, Math::Sin(AngleRad) * InnerLogRingRadiusCm, 0.0);

	FHitResult Hit;
	bool bHit = System::LineTraceSingleByChannel(ProbeXY + FVector(0.0, 0.0, 500.0), ProbeXY - FVector(0.0, 0.0, 500.0), ETraceTypeQuery::Visibility, false, IgnoreActors, EDrawDebugTrace::None, Hit, true);
	FVector PlacePos = bHit ? (Hit.Location + FVector(0.0, 0.0, 22.0)) : (ProbeXY + FVector(0.0, 0.0, 22.0));
	if (bHit) GroundSnappedCount += 1;

	AStaticMeshActor LogBench = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), PlacePos, FRotator(90.0, AngleDeg + 90.0, 0.0)));
	if (LogBench != nullptr)
	{
		LogBench.Modify();
		LogBench.SetActorLabel(f"Campsite_LogBench_{LIdx}");
		LogBench.Tags.Add(n"SetDressing");
		LogBench.Tags.Add(n"CampsiteProp");
		LogBench.SetActorScale3D(FVector(0.42, 0.42, 1.75));
		if (LogBench.StaticMeshComponent != nullptr && CylinderMesh != nullptr)
		{
			LogBench.StaticMeshComponent.SetStaticMesh(CylinderMesh);
		}
		PropsSpawned += 1;
	}
}

// Outer ring: tents facing inward toward the firepit with wide angular spacing
for (int32 TIdx = 0; TIdx < TentCount; ++TIdx)
{
	float64 AngleDeg = (float64(TIdx) * 110.0) - 35.0;
	float64 AngleRad = Math::DegreesToRadians(AngleDeg);
	FVector ProbeXY = CampCenter + FVector(Math::Cos(AngleRad) * OuterTentRingRadiusCm, Math::Sin(AngleRad) * OuterTentRingRadiusCm, 0.0);

	FHitResult Hit;
	bool bHit = System::LineTraceSingleByChannel(ProbeXY + FVector(0.0, 0.0, 600.0), ProbeXY - FVector(0.0, 0.0, 600.0), ETraceTypeQuery::Visibility, false, IgnoreActors, EDrawDebugTrace::None, Hit, true);
	FVector PlacePos = bHit ? (Hit.Location + FVector(0.0, 0.0, 95.0)) : (ProbeXY + FVector(0.0, 0.0, 95.0));
	if (bHit) GroundSnappedCount += 1;

	AStaticMeshActor Tent = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), PlacePos, FRotator(0.0, AngleDeg + 180.0, 0.0)));
	if (Tent != nullptr)
	{
		Tent.Modify();
		Tent.SetActorLabel(f"Campsite_Tent_{TIdx}");
		Tent.Tags.Add(n"SetDressing");
		Tent.Tags.Add(n"CampsiteProp");
		Tent.SetActorScale3D(FVector(2.6, 2.2, 1.9));
		if (Tent.StaticMeshComponent != nullptr && ConeMesh != nullptr)
		{
			Tent.StaticMeshComponent.SetStaticMesh(ConeMesh);
		}
		PropsSpawned += 1;
	}
}

// Mid-ring supply crates offset between log benches and tents
for (int32 SIdx = 0; SIdx < SupplyPackCount; ++SIdx)
{
	float64 AngleDeg = (float64(SIdx) * 85.0) + 55.0;
	float64 AngleRad = Math::DegreesToRadians(AngleDeg);
	float64 RadiusCm = 410.0 + float64((SIdx % 2) * 55);
	FVector ProbeXY = CampCenter + FVector(Math::Cos(AngleRad) * RadiusCm, Math::Sin(AngleRad) * RadiusCm, 0.0);

	FHitResult Hit;
	bool bHit = System::LineTraceSingleByChannel(ProbeXY + FVector(0.0, 0.0, 500.0), ProbeXY - FVector(0.0, 0.0, 500.0), ETraceTypeQuery::Visibility, false, IgnoreActors, EDrawDebugTrace::None, Hit, true);
	FVector PlacePos = bHit ? (Hit.Location + FVector(0.0, 0.0, 30.0)) : (ProbeXY + FVector(0.0, 0.0, 30.0));
	if (bHit) GroundSnappedCount += 1;

	AStaticMeshActor Supply = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), PlacePos, FRotator(0.0, AngleDeg + 25.0, 0.0)));
	if (Supply != nullptr)
	{
		Supply.Modify();
		Supply.SetActorLabel(f"Campsite_SupplyCrate_{SIdx}");
		Supply.Tags.Add(n"SetDressing");
		Supply.Tags.Add(n"CampsiteProp");
		Supply.SetActorScale3D(FVector(0.75, 0.55, 0.6));
		if (Supply.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Supply.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		PropsSpawned += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("propsSpawned", PropsSpawned);
Report.SetNumberField("groundSnappedCount", GroundSnappedCount);
Report.SetNumberField("innerLogRadiusCm", InnerLogRingRadiusCm);
Report.SetNumberField("outerTentRadiusCm", OuterTentRingRadiusCm);

Log(f"Scattered {PropsSpawned} campsite props around firepit ({GroundSnappedCount} ground-snapped via trace).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
