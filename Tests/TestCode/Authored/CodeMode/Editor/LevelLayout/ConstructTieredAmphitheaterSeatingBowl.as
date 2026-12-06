/**
 * @version v1
 * @summary Constructs a semicircular tiered amphitheater seating bowl split by radial aisles with sightline elevation checks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * construct-tiered-amphitheater-seating-bowl
 */
/**
 * @begin construct-tiered-amphitheater-seating-bowl
 * @summary Generates concentric rising seating arcs around a central performance stage while carving radial pedestrian aisles and verifying sightline angles.
 * @topic CodeMode
 */
FVector StageCenter(0.0, 0.0, 0.0);
int32 TierCount = 7;
float64 InnerRadiusCm = 520.0;
float64 TierDepthCm = 110.0;
float64 TierRiseCm = 48.0;
int32 ArcSegmentsPerTier = 12;
float64 TotalSweepDeg = 180.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));
UStaticMesh CylinderMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cylinder.Cylinder"));

// Central semicircular stage floor
AStaticMeshActor Stage = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), StageCenter + FVector(0.0, 0.0, 20.0), FRotator::ZeroRotator));
if (Stage != nullptr)
{
	Stage.Modify();
	Stage.SetActorLabel("Amphitheater_StageFloor");
	Stage.Tags.Add(n"GreyboxAmphitheater");
	Stage.SetActorScale3D(FVector(8.0, 8.0, 0.4));
	if (Stage.StaticMeshComponent != nullptr && CylinderMesh != nullptr)
	{
		Stage.StaticMeshComponent.SetStaticMesh(CylinderMesh);
	}
}

int32 BenchSegmentsSpawned = 0;
int32 AisleSlotsSkipped = 0;
float64 MinSightlineDeg = 90.0;
float64 StepDeg = TotalSweepDeg / float64(ArcSegmentsPerTier);

for (int32 TierIdx = 0; TierIdx < TierCount; ++TierIdx)
{
	float64 RadiusCm = InnerRadiusCm + (float64(TierIdx) * TierDepthCm);
	float64 TierZ = float64(TierIdx + 1) * TierRiseCm;
	float64 EyeZ = TierZ + 110.0;
	float64 SightlineDeg = Math::RadiansToDegrees(Math::Atan2(EyeZ - 40.0, RadiusCm));
	if (SightlineDeg < MinSightlineDeg)
	{
		MinSightlineDeg = SightlineDeg;
	}

	float64 ChordLenCm = 2.0 * RadiusCm * Math::Sin(Math::DegreesToRadians(StepDeg * 0.5));

	for (int32 SegIdx = 0; SegIdx < ArcSegmentsPerTier; ++SegIdx)
	{
		// Leave two radial pedestrian aisles at segments 3 and 8
		if (SegIdx == 3 || SegIdx == 8)
		{
			AisleSlotsSkipped += 1;
			continue;
		}

		float64 AngleDeg = -90.0 + ((float64(SegIdx) + 0.5) * StepDeg);
		float64 AngleRad = Math::DegreesToRadians(AngleDeg);
		FVector SegPos = StageCenter + FVector(Math::Cos(AngleRad) * RadiusCm, Math::Sin(AngleRad) * RadiusCm, TierZ - (TierRiseCm * 0.5));
		FRotator SegRot(0.0, AngleDeg + 90.0, 0.0);

		AStaticMeshActor Bench = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), SegPos, SegRot));
		if (Bench != nullptr)
		{
			Bench.Modify();
			Bench.SetActorLabel(f"Amphitheater_T{TierIdx}_Seg{SegIdx}");
			Bench.Tags.Add(n"GreyboxAmphitheater");
			Bench.SetActorScale3D(FVector(ChordLenCm / 100.0, TierDepthCm / 100.0, TierRiseCm / 100.0));
			if (Bench.StaticMeshComponent != nullptr && CubeMesh != nullptr)
			{
				Bench.StaticMeshComponent.SetStaticMesh(CubeMesh);
			}
			BenchSegmentsSpawned += 1;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("tierCount", TierCount);
Report.SetNumberField("benchSegmentsSpawned", BenchSegmentsSpawned);
Report.SetNumberField("aisleSlotsCarved", AisleSlotsSkipped);
Report.SetNumberField("minSightlineAngleDeg", MinSightlineDeg);
Report.SetNumberField("outerRadiusCm", InnerRadiusCm + float64(TierCount) * TierDepthCm);

Log(f"Built {TierCount}-tier amphitheater bowl with {BenchSegmentsSpawned} seating arcs and {AisleSlotsSkipped} radial aisle gaps (min sightline {MinSightlineDeg} deg).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
