/**
 * @version v1
 * @summary Borders urban plaza edges with rhythmic stone planters, protective bollards, and crosswalk entrance clearances.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * cluster-foliage-planters-and-bollards-at-plaza-edges
 */
/**
 * @begin cluster-foliage-planters-and-bollards-at-plaza-edges
 * @summary Walks the four perimeter sides of a PlazaBounds actor, alternating stone planters and pedestrian bollards while keeping central crosswalk entrances unobstructed.
 * @topic CodeMode
 */
TArray<AActor> PlazaActors;
GetAllActorsOfClassWithTag(n"PlazaBounds", PlazaActors);

FVector PlazaCenter(0.0, 0.0, 0.0);
FVector PlazaExtent(1200.0, 1000.0, 20.0);
if (PlazaActors.Num() > 0 && PlazaActors[0] != nullptr)
{
	PlazaActors[0].GetActorBounds(true, PlazaCenter, PlazaExtent);
}

float64 EdgeInsetCm = 85.0;
float64 CrosswalkGapHalfWidthCm = 240.0;
float64 ModuleStepCm = 210.0;
float64 DeckTopZ = PlazaCenter.Z + PlazaExtent.Z;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));
UStaticMesh CylinderMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cylinder.Cylinder"));

int32 PlantersSpawned = 0;
int32 BollardsSpawned = 0;
int32 CrosswalkGapsPreserved = 0;

// Perimeter edges: 0 = South, 1 = North, 2 = West, 3 = East
for (int32 Edge = 0; Edge < 4; ++Edge)
{
	bool bHorizontal = (Edge == 0 || Edge == 1);
	float64 EdgeHalfLen = bHorizontal ? (PlazaExtent.X - EdgeInsetCm) : (PlazaExtent.Y - EdgeInsetCm);
	float64 FixedCoord = bHorizontal
		? ((Edge == 0 ? -1.0 : 1.0) * (PlazaExtent.Y - EdgeInsetCm))
		: ((Edge == 2 ? -1.0 : 1.0) * (PlazaExtent.X - EdgeInsetCm));

	int32 SlotCount = Math::Max(2, int32(Math::Floor((EdgeHalfLen * 2.0) / ModuleStepCm)));
	float64 Step = (EdgeHalfLen * 2.0) / float64(SlotCount);

	for (int32 SIdx = 0; SIdx <= SlotCount; ++SIdx)
	{
		float64 Along = -EdgeHalfLen + (float64(SIdx) * Step);

		// Preserve central pedestrian crosswalk openings on all 4 sides
		if (Math::Abs(Along) < CrosswalkGapHalfWidthCm)
		{
			CrosswalkGapsPreserved += 1;
			continue;
		}

		FVector SlotPos = bHorizontal
			? FVector(PlazaCenter.X + Along, PlazaCenter.Y + FixedCoord, DeckTopZ)
			: FVector(PlazaCenter.X + FixedCoord, PlazaCenter.Y + Along, DeckTopZ);

		if (SIdx % 3 == 0)
		{
			// Stone foliage planter box
			AStaticMeshActor Planter = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), SlotPos + FVector(0.0, 0.0, 38.0), FRotator::ZeroRotator));
			if (Planter != nullptr)
			{
				Planter.Modify();
				Planter.SetActorLabel(f"Plaza_Edge{Edge}_Planter_{SIdx}");
				Planter.Tags.Add(n"SetDressing");
				Planter.Tags.Add(n"PlazaPerimeter");
				Planter.SetActorScale3D(FVector(1.35, 1.35, 0.76));
				if (Planter.StaticMeshComponent != nullptr && CubeMesh != nullptr)
				{
					Planter.StaticMeshComponent.SetStaticMesh(CubeMesh);
				}
				PlantersSpawned += 1;
			}
		}
		else
		{
			// Protective pedestrian steel bollard
			AStaticMeshActor Bollard = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), SlotPos + FVector(0.0, 0.0, 45.0), FRotator::ZeroRotator));
			if (Bollard != nullptr)
			{
				Bollard.Modify();
				Bollard.SetActorLabel(f"Plaza_Edge{Edge}_Bollard_{SIdx}");
				Bollard.Tags.Add(n"SetDressing");
				Bollard.Tags.Add(n"PlazaPerimeter");
				Bollard.SetActorScale3D(FVector(0.22, 0.22, 0.9));
				if (Bollard.StaticMeshComponent != nullptr && CylinderMesh != nullptr)
				{
					Bollard.StaticMeshComponent.SetStaticMesh(CylinderMesh);
				}
				BollardsSpawned += 1;
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("plantersSpawned", PlantersSpawned);
Report.SetNumberField("bollardsSpawned", BollardsSpawned);
Report.SetNumberField("crosswalkSlotsKeptClear", CrosswalkGapsPreserved);
Report.SetNumberField("crosswalkWidthCm", CrosswalkGapHalfWidthCm * 2.0);

Log(f"Dressed plaza perimeter with {PlantersSpawned} stone planters and {BollardsSpawned} bollards while keeping {CrosswalkGapsPreserved} crosswalk slots clear.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
