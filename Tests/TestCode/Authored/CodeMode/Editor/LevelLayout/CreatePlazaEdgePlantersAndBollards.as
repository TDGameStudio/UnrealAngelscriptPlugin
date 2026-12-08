/**
 * @version v1
 * @summary Borders urban plaza edges with rhythmic stone planters, protective bollards, and crosswalk entrance clearances.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * create-plaza-edge-planters-and-bollards
 */
/**
 * @begin create-plaza-edge-planters-and-bollards
 * @summary Walks the four perimeter sides of a PlazaBounds actor, alternating stone planters and pedestrian bollards while keeping central crosswalk entrances unobstructed.
 * @topic CodeMode
 */
TArray<AActor> PlazaActors;
GetAllActorsOfClassWithTag(FName("PlazaBounds"), PlazaActors);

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

	int32 SlotCount = FMath::Max(2, FMath::FloorToInt((EdgeHalfLen * 2.0) / ModuleStepCm));
	float64 Step = (EdgeHalfLen * 2.0) / float64(SlotCount);

	for (int32 SIdx = 0; SIdx <= SlotCount; ++SIdx)
	{
		float64 Along = -EdgeHalfLen + (float64(SIdx) * Step);

		// Preserve central pedestrian crosswalk openings on all 4 sides
		if (FMath::Abs(Along) < CrosswalkGapHalfWidthCm)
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
			AStaticMeshActor Planter = SpawnActor(AStaticMeshActor::StaticClass(), SlotPos + FVector(0.0, 0.0, 38.0), FRotator::ZeroRotator);
			if (Planter != nullptr)
			{
				Planter.Modify();
				Planter.Tags.Add(FName(FString::Format("Plaza_Edge{}_Planter_{}", Edge, SIdx)));
				Planter.Tags.Add(FName("SetDressing"));
				Planter.Tags.Add(FName("PlazaPerimeter"));
				Planter.SetActorScale3D(FVector(1.35, 1.35, 0.76));
				PlantersSpawned += 1;
			}
		}
		else
		{
			// Protective pedestrian steel bollard
			AStaticMeshActor Bollard = SpawnActor(AStaticMeshActor::StaticClass(), SlotPos + FVector(0.0, 0.0, 45.0), FRotator::ZeroRotator);
			if (Bollard != nullptr)
			{
				Bollard.Modify();
				Bollard.Tags.Add(FName(FString::Format("Plaza_Edge{}_Bollard_{}", Edge, SIdx)));
				Bollard.Tags.Add(FName("SetDressing"));
				Bollard.Tags.Add(FName("PlazaPerimeter"));
				Bollard.SetActorScale3D(FVector(0.22, 0.22, 0.9));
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

UE_LOGFMT(LogAngelscript, Log, "Dressed plaza perimeter with {} stone planters and {} bollards while keeping {} crosswalk slots clear.", PlantersSpawned, BollardsSpawned, CrosswalkGapsPreserved);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
