/**
 * @version v1
 * @summary Scatters ground debris clusters and dampness puddle decals near room wall perimeters using floor traces.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:PhysicsQuery
 *
 * scatter-ground-debris-and-puddle-decals-near-walls
 */
/**
 * @begin scatter-ground-debris-and-puddle-decals-near-walls
 * @summary Samples floor strips offset inward from tagged WallPerimeterAnchor actors and spawns ground-snapped debris props and floor-projected decal actors.
 * @topic CodeMode
 */
TArray<AActor> WallAnchors;
GetAllActorsOfClassWithTag(n"WallPerimeterAnchor", WallAnchors);

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

float64 InwardOffsetCm = 75.0;
int32 SamplesPerWall = 4;
int32 DebrisSpawned = 0;
int32 PuddleDecalsSpawned = 0;
TArray<AActor> IgnoreActors;

for (int32 WIdx = 0; WIdx < WallAnchors.Num(); ++WIdx)
{
	AActor Wall = WallAnchors[WIdx];
	if (Wall == nullptr)
	{
		continue;
	}

	FVector WallPos = Wall.GetActorLocation();
	FVector ForwardDir = Wall.GetActorForwardVector();
	FVector RightDir = Wall.GetActorRightVector();

	for (int32 SIdx = 0; SIdx < SamplesPerWall; ++SIdx)
	{
		int32 Seed = (WIdx * 43) + (SIdx * 19);
		float64 AlongOffset = (float64(SIdx) - 1.5) * 185.0;
		float64 LateralJitter = InwardOffsetCm + float64(Seed % 45);
		FVector ProbePos = WallPos + (RightDir * AlongOffset) + (ForwardDir * LateralJitter);

		FHitResult GroundHit;
		bool bHit = System::LineTraceSingleByChannel(ProbePos + FVector(0.0, 0.0, 300.0), ProbePos - FVector(0.0, 0.0, 400.0), ETraceTypeQuery::Visibility, false, IgnoreActors, EDrawDebugTrace::None, GroundHit, true);
		if (!bHit)
		{
			continue;
		}

		if (Seed % 3 == 0)
		{
			// Spawn downward-projected puddle / grime decal flush with the floor
			ADecalActor Puddle = Cast<ADecalActor>(Actor::SpawnActor(ADecalActor::StaticClass(), GroundHit.Location + FVector(0.0, 0.0, 4.0), FRotator(-90.0, float64(Seed % 360), 0.0)));
			if (Puddle != nullptr)
			{
				Puddle.Modify();
				Puddle.SetActorLabel(f"NearWall_PuddleDecal_{WIdx}_{SIdx}");
				Puddle.Tags.Add(n"SetDressing");
				Puddle.Tags.Add(n"GroundDecal");
				float64 RadiusScale = 0.65 + (float64(Seed % 5) * 0.14);
				Puddle.SetActorScale3D(FVector(0.25, RadiusScale, RadiusScale));
				PuddleDecalsSpawned += 1;
			}
		}
		else
		{
			// Spawn low-profile rubble / debris chunk snapped to ground hit
			float64 ScaleX = 0.18 + (float64(Seed % 4) * 0.06);
			float64 ScaleY = 0.15 + (float64((Seed + 2) % 4) * 0.05);
			float64 ScaleZ = 0.08 + (float64((Seed + 1) % 3) * 0.04);
			FVector DebrisPos = GroundHit.Location + FVector(0.0, 0.0, ScaleZ * 50.0);

			AStaticMeshActor Debris = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), DebrisPos, FRotator(0.0, float64(Seed % 360), 0.0)));
			if (Debris != nullptr)
			{
				Debris.Modify();
				Debris.SetActorLabel(f"NearWall_Debris_{WIdx}_{SIdx}");
				Debris.Tags.Add(n"SetDressing");
				Debris.Tags.Add(n"GroundDebris");
				Debris.SetActorScale3D(FVector(ScaleX, ScaleY, ScaleZ));
				if (Debris.StaticMeshComponent != nullptr && CubeMesh != nullptr)
				{
					Debris.StaticMeshComponent.SetStaticMesh(CubeMesh);
				}
				DebrisSpawned += 1;
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("wallAnchorsProcessed", WallAnchors.Num());
Report.SetNumberField("debrisChunksSpawned", DebrisSpawned);
Report.SetNumberField("puddleDecalsSpawned", PuddleDecalsSpawned);

Log(f"Scattered {DebrisSpawned} debris chunks and {PuddleDecalsSpawned} puddle decals along {WallAnchors.Num()} wall perimeters.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
