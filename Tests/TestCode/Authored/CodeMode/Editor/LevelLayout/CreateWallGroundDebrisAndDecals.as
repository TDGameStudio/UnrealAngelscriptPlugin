/**
 * @version v1
 * @summary Scatters ground debris clusters and dampness puddle decals near room wall perimeters using floor traces.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:PhysicsQuery
 *
 * create-wall-ground-debris-and-decals
 */
/**
 * @begin create-wall-ground-debris-and-decals
 * @summary Samples floor strips offset inward from tagged WallPerimeterAnchor actors and spawns ground-snapped debris props and floor-projected decal actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available.");
}

TArray<AActor> WallAnchors;
GetAllActorsOfClassWithTag(FName("WallPerimeterAnchor"), WallAnchors);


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
	FVector ForwardDir = Wall.GetActorRotation().Vector();
	FVector RightDir = Wall.GetActorRotation().GetRightVector();

	for (int32 SIdx = 0; SIdx < SamplesPerWall; ++SIdx)
	{
		int32 Seed = (WIdx * 43) + (SIdx * 19);
		float64 AlongOffset = (float64(SIdx) - 1.5) * 185.0;
		float64 LateralJitter = InwardOffsetCm + float64(Seed % 45);
		FVector ProbePos = WallPos + (RightDir * AlongOffset) + (ForwardDir * LateralJitter);

		FHitResult GroundHit;
		bool bHit = World.LineTraceSingleByChannel(GroundHit, ProbePos + FVector(0.0, 0.0, 300.0), ProbePos - FVector(0.0, 0.0, 400.0), ECollisionChannel::ECC_Visibility);
		if (!bHit)
		{
			continue;
		}

		if (Seed % 3 == 0)
		{
			// Spawn downward-projected puddle / grime decal flush with the floor
			ADecalActor Puddle = SpawnActor(ADecalActor::StaticClass(), GroundHit.Location + FVector(0.0, 0.0, 4.0), FRotator(-90.0, float64(Seed % 360), 0.0));
			if (Puddle != nullptr)
			{
				Puddle.Modify();
				Puddle.Tags.Add(FName(FString::Format("NearWall_PuddleDecal_{}_{}", WIdx, SIdx)));
				Puddle.Tags.Add(FName("SetDressing"));
				Puddle.Tags.Add(FName("GroundDecal"));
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

			AStaticMeshActor Debris = SpawnActor(AStaticMeshActor::StaticClass(), DebrisPos, FRotator(0.0, float64(Seed % 360), 0.0));
			if (Debris != nullptr)
			{
				Debris.Modify();
				Debris.Tags.Add(FName(FString::Format("NearWall_Debris_{}_{}", WIdx, SIdx)));
				Debris.Tags.Add(FName("SetDressing"));
				Debris.Tags.Add(FName("GroundDebris"));
				Debris.SetActorScale3D(FVector(ScaleX, ScaleY, ScaleZ));
				DebrisSpawned += 1;
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("wallAnchorsProcessed", WallAnchors.Num());
Report.SetNumberField("debrisChunksSpawned", DebrisSpawned);
Report.SetNumberField("puddleDecalsSpawned", PuddleDecalsSpawned);

UE_LOGFMT(LogAngelscript, Log, "Scattered {} debris chunks and {} puddle decals along {} wall perimeters.", DebrisSpawned, PuddleDecalsSpawned, WallAnchors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
