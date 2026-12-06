/**
 * @version v1
 * @summary Places alternating streetlamp poles and sidewalk benches along road spline components aligned to curb tangents.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * place-streetlamp-and-bench-pairs-along-road-spline
 */
/**
 * @begin place-streetlamp-and-bench-pairs-along-road-spline
 * @summary Samples USplineComponent curves on RoadSpline actors at fixed curb intervals and spawns streetlamps, spotlights, and sidewalk benches on both sides.
 * @topic CodeMode
 */
TArray<AActor> RoadActors;
GetAllActorsOfClassWithTag(n"RoadSpline", RoadActors);

float64 SpacingCm = 900.0;
float64 CurbOffsetCm = 460.0;
float64 LampHeightCm = 520.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));
UStaticMesh CylinderMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cylinder.Cylinder"));

int32 SplinesProcessed = 0;
int32 LampsSpawned = 0;
int32 BenchesSpawned = 0;

for (int32 RIdx = 0; RIdx < RoadActors.Num(); ++RIdx)
{
	AActor Road = RoadActors[RIdx];
	if (Road == nullptr)
	{
		continue;
	}

	TArray<USplineComponent> Splines;
	Road.GetComponentsByClass(Splines);
	for (int32 SIdx = 0; SIdx < Splines.Num(); ++SIdx)
	{
		USplineComponent Spline = Splines[SIdx];
		if (Spline == nullptr)
		{
			continue;
		}

		float64 SplineLen = Spline.GetSplineLength();
		int32 StationCount = int32(Math::Floor(SplineLen / SpacingCm));
		SplinesProcessed += 1;

		for (int32 Step = 0; Step <= StationCount; ++Step)
		{
			float64 Dist = float64(Step) * SpacingCm;
			FVector CenterPos = Spline.GetLocationAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::World);
			FVector Tangent = Spline.GetDirectionAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::World);
			FVector RightVec = FVector::CrossProduct(FVector::UpVector, Tangent).GetSafeNormal();
			float64 RoadYawDeg = Math::RadiansToDegrees(Math::Atan2(Tangent.Y, Tangent.X));

			for (int32 Side = 0; Side < 2; ++Side)
			{
				float64 SideSign = Side == 0 ? -1.0 : 1.0;
				FVector CurbPos = CenterPos + (RightVec * (SideSign * CurbOffsetCm));

				// Spawn streetlamp pole and downward streetlight
				AStaticMeshActor Pole = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), CurbPos + FVector(0.0, 0.0, LampHeightCm * 0.5), FRotator(0.0, RoadYawDeg, 0.0)));
				if (Pole != nullptr)
				{
					Pole.Modify();
					Pole.SetActorLabel(f"Road_{RIdx}_LampPole_{Step}_{Side}");
					Pole.Tags.Add(n"SetDressing");
					Pole.Tags.Add(n"StreetFurniture");
					Pole.SetActorScale3D(FVector(0.18, 0.18, LampHeightCm / 100.0));
					if (Pole.StaticMeshComponent != nullptr && CylinderMesh != nullptr)
					{
						Pole.StaticMeshComponent.SetStaticMesh(CylinderMesh);
					}
					LampsSpawned += 1;
				}

				ASpotLight LampLight = Cast<ASpotLight>(Actor::SpawnActor(ASpotLight::StaticClass(), CurbPos + FVector(0.0, 0.0, LampHeightCm - 15.0) - (RightVec * (SideSign * 65.0)), FRotator(-80.0, RoadYawDeg, 0.0)));
				if (LampLight != nullptr)
				{
					LampLight.Modify();
					LampLight.SetActorLabel(f"Road_{RIdx}_LampLight_{Step}_{Side}");
					LampLight.Tags.Add(n"StreetFurniture");
					if (LampLight.SpotLightComponent != nullptr)
					{
						LampLight.SpotLightComponent.SetIntensity(6500.0);
						LampLight.SpotLightComponent.SetAttenuationRadius(1100.0);
						LampLight.SpotLightComponent.SetOuterConeAngle(58.0);
					}
				}

				// Place sidewalk bench mid-bay between streetlamps
				if (Step < StationCount)
				{
					float64 BenchDist = Dist + (SpacingCm * 0.5);
					FVector BenchCenter = Spline.GetLocationAtDistanceAlongSpline(BenchDist, ESplineCoordinateSpace::World);
					FVector BenchTangent = Spline.GetDirectionAtDistanceAlongSpline(BenchDist, ESplineCoordinateSpace::World);
					FVector BenchRight = FVector::CrossProduct(FVector::UpVector, BenchTangent).GetSafeNormal();
					float64 BenchYaw = Math::RadiansToDegrees(Math::Atan2(BenchTangent.Y, BenchTangent.X)) + (Side == 0 ? 0.0 : 180.0);

					FVector BenchPos = BenchCenter + (BenchRight * (SideSign * (CurbOffsetCm + 75.0))) + FVector(0.0, 0.0, 28.0);
					AStaticMeshActor Bench = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), BenchPos, FRotator(0.0, BenchYaw, 0.0)));
					if (Bench != nullptr)
					{
						Bench.Modify();
						Bench.SetActorLabel(f"Road_{RIdx}_Bench_{Step}_{Side}");
						Bench.Tags.Add(n"SetDressing");
						Bench.Tags.Add(n"StreetFurniture");
						Bench.SetActorScale3D(FVector(1.85, 0.62, 0.55));
						if (Bench.StaticMeshComponent != nullptr && CubeMesh != nullptr)
						{
							Bench.StaticMeshComponent.SetStaticMesh(CubeMesh);
						}
						BenchesSpawned += 1;
					}
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("splinesProcessed", SplinesProcessed);
Report.SetNumberField("spacingCm", SpacingCm);
Report.SetNumberField("lampsSpawned", LampsSpawned);
Report.SetNumberField("benchesSpawned", BenchesSpawned);

Log(f"Placed {LampsSpawned} streetlamps and {BenchesSpawned} sidewalk benches along {SplinesProcessed} road splines.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
