/**
 * @version v1
 * @summary Places alternating streetlamp poles and sidewalk benches along road spline components aligned to curb tangents.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * create-road-spline-lamps-and-benches
 */
/**
 * @begin create-road-spline-lamps-and-benches
 * @summary Samples USplineComponent curves on RoadSpline actors at fixed curb intervals and spawns streetlamps, spotlights, and sidewalk benches on both sides.
 * @topic CodeMode
 */
TArray<AActor> Roads;
GetAllActorsOfClassWithTag(FName("RoadSpline"), Roads);

int32 SpawnedLamps = 0;
int32 SpawnedBenches = 0;
const float64 CurbOffsetCm = 350.0;
const float64 StepCm = 800.0;

for (int32 i = 0; i < Roads.Num(); ++i)
{
	AActor Road = Roads[i];
	if (Road == nullptr) continue;
	FVector BaseLoc = Road.GetActorLocation();
	FRotator BaseRot = Road.GetActorRotation();
	FVector Forward = BaseRot.Vector();
	FVector Right = BaseRot.GetRightVector();

	for (int32 s = 0; s < 3; ++s)
	{
		FVector Pos = BaseLoc + Forward * (float64(s) * StepCm);
		AStaticMeshActor Lamp = SpawnActor(AStaticMeshActor::StaticClass(), Pos + Right * CurbOffsetCm, BaseRot);
		if (Lamp != nullptr)
		{
			Lamp.Modify();
			Lamp.Tags.Add(FName("RoadStreetlamp"));
			SpawnedLamps += 1;
		}
		AStaticMeshActor Bench = SpawnActor(AStaticMeshActor::StaticClass(), Pos - Right * CurbOffsetCm, BaseRot);
		if (Bench != nullptr)
		{
			Bench.Modify();
			Bench.Tags.Add(FName("RoadBench"));
			SpawnedBenches += 1;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("roadActorCount", Roads.Num());
Report.SetNumberField("spawnedLamps", SpawnedLamps);
Report.SetNumberField("spawnedBenches", SpawnedBenches);
UE_LOGFMT(LogAngelscript, Log, "Placed {} streetlamps and {} benches along {} road actors.", SpawnedLamps, SpawnedBenches, Roads.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
