/**
 * @version v1
 * @summary Scatters campsite props in concentric clearance rings around a firepit anchor with terrain-normal snapping.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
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
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available.");
}

TArray<AActor> FirepitAnchors;
GetAllActorsOfClassWithTag(FName("CampsiteFirepit"), FirepitAnchors);
FVector CampCenter = (FirepitAnchors.Num() > 0 && FirepitAnchors[0] != nullptr) ? FirepitAnchors[0].GetActorLocation() : FVector(0.0, 0.0, 0.0);

float64 InnerLogRingRadiusCm = 240.0;
float64 OuterTentRingRadiusCm = 620.0;
int32 LogBenchCount = 3;
int32 TentCount = 3;
int32 SupplyPackCount = 4;


TArray<AActor> IgnoreActors;
int32 PropsSpawned = 0;
int32 GroundSnappedCount = 0;

// Inner ring: sitting logs tangential to firepit
for (int32 LIdx = 0; LIdx < LogBenchCount; ++LIdx)
{
	float64 AngleDeg = (float64(LIdx) * 115.0) + 20.0;
	float64 AngleRad = FMath::DegreesToRadians(AngleDeg);
	FVector ProbeXY = CampCenter + FVector(FMath::Cos(AngleRad) * InnerLogRingRadiusCm, FMath::Sin(AngleRad) * InnerLogRingRadiusCm, 0.0);

	FHitResult Hit;
	bool bHit = World.LineTraceSingleByChannel(Hit, ProbeXY + FVector(0.0, 0.0, 500.0), ProbeXY - FVector(0.0, 0.0, 500.0), ECollisionChannel::ECC_Visibility);
	FVector PlacePos = bHit ? (Hit.Location + FVector(0.0, 0.0, 22.0)) : (ProbeXY + FVector(0.0, 0.0, 22.0));
	if (bHit) GroundSnappedCount += 1;

	AStaticMeshActor LogBench = SpawnActor(AStaticMeshActor::StaticClass(), PlacePos, FRotator(90.0, AngleDeg + 90.0, 0.0));
	if (LogBench != nullptr)
	{
		LogBench.Modify();
		LogBench.Tags.Add(FName(FString::Format("Campsite_LogBench_{}", LIdx)));
		LogBench.Tags.Add(FName("SetDressing"));
		LogBench.Tags.Add(FName("CampsiteProp"));
		LogBench.SetActorScale3D(FVector(0.42, 0.42, 1.75));
		PropsSpawned += 1;
	}
}

// Outer ring: tents facing inward toward the firepit with wide angular spacing
for (int32 TIdx = 0; TIdx < TentCount; ++TIdx)
{
	float64 AngleDeg = (float64(TIdx) * 110.0) - 35.0;
	float64 AngleRad = FMath::DegreesToRadians(AngleDeg);
	FVector ProbeXY = CampCenter + FVector(FMath::Cos(AngleRad) * OuterTentRingRadiusCm, FMath::Sin(AngleRad) * OuterTentRingRadiusCm, 0.0);

	FHitResult Hit;
	bool bHit = World.LineTraceSingleByChannel(Hit, ProbeXY + FVector(0.0, 0.0, 600.0), ProbeXY - FVector(0.0, 0.0, 600.0), ECollisionChannel::ECC_Visibility);
	FVector PlacePos = bHit ? (Hit.Location + FVector(0.0, 0.0, 95.0)) : (ProbeXY + FVector(0.0, 0.0, 95.0));
	if (bHit) GroundSnappedCount += 1;

	AStaticMeshActor Tent = SpawnActor(AStaticMeshActor::StaticClass(), PlacePos, FRotator(0.0, AngleDeg + 180.0, 0.0));
	if (Tent != nullptr)
	{
		Tent.Modify();
		Tent.Tags.Add(FName(FString::Format("Campsite_Tent_{}", TIdx)));
		Tent.Tags.Add(FName("SetDressing"));
		Tent.Tags.Add(FName("CampsiteProp"));
		Tent.SetActorScale3D(FVector(2.6, 2.2, 1.9));
		PropsSpawned += 1;
	}
}

// Mid-ring supply crates offset between log benches and tents
for (int32 SIdx = 0; SIdx < SupplyPackCount; ++SIdx)
{
	float64 AngleDeg = (float64(SIdx) * 85.0) + 55.0;
	float64 AngleRad = FMath::DegreesToRadians(AngleDeg);
	float64 RadiusCm = 410.0 + float64((SIdx % 2) * 55);
	FVector ProbeXY = CampCenter + FVector(FMath::Cos(AngleRad) * RadiusCm, FMath::Sin(AngleRad) * RadiusCm, 0.0);

	FHitResult Hit;
	bool bHit = World.LineTraceSingleByChannel(Hit, ProbeXY + FVector(0.0, 0.0, 500.0), ProbeXY - FVector(0.0, 0.0, 500.0), ECollisionChannel::ECC_Visibility);
	FVector PlacePos = bHit ? (Hit.Location + FVector(0.0, 0.0, 30.0)) : (ProbeXY + FVector(0.0, 0.0, 30.0));
	if (bHit) GroundSnappedCount += 1;

	AStaticMeshActor Supply = SpawnActor(AStaticMeshActor::StaticClass(), PlacePos, FRotator(0.0, AngleDeg + 25.0, 0.0));
	if (Supply != nullptr)
	{
		Supply.Modify();
		Supply.Tags.Add(FName(FString::Format("Campsite_SupplyCrate_{}", SIdx)));
		Supply.Tags.Add(FName("SetDressing"));
		Supply.Tags.Add(FName("CampsiteProp"));
		Supply.SetActorScale3D(FVector(0.75, 0.55, 0.6));
		PropsSpawned += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("propsSpawned", PropsSpawned);
Report.SetNumberField("groundSnappedCount", GroundSnappedCount);
Report.SetNumberField("innerLogRadiusCm", InnerLogRingRadiusCm);
Report.SetNumberField("outerTentRadiusCm", OuterTentRingRadiusCm);

UE_LOGFMT(LogAngelscript, Log, "Scattered {} campsite props around firepit ({} ground-snapped via trace).", PropsSpawned, GroundSnappedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
