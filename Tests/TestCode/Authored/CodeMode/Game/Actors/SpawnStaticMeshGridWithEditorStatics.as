/**
 * @version v1
 * @summary Spawns a rectangular calibration grid of static mesh actors using UEditorStatics with tagged coordinates.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * spawn-static-mesh-grid-with-editor-statics
 */
/**
 * @begin spawn-static-mesh-grid-with-editor-statics
 * @summary Creates a three-by-four grid of AStaticMeshActor instances via UEditorStatics::SpawnStaticMeshActorDirect and records their world positions.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for grid spawning.");
}

int32 Rows = 3;
int32 Columns = 4;
float64 SpacingCm = 250.0;
FVector Origin(0.0, 0.0, 100.0);

FJsonArray SpawnedEntries;
int32 SpawnedCount = 0;

for (int32 Row = 0; Row < Rows; ++Row)
{
	for (int32 Col = 0; Col < Columns; ++Col)
	{
		FVector Location = Origin + FVector(Row * SpacingCm, Col * SpacingCm, 0.0);
		AStaticMeshActor MeshActor = Cast<AStaticMeshActor>(SpawnActor(AStaticMeshActor::StaticClass(), Location, FRotator::ZeroRotator));
		if (MeshActor == nullptr)
		{
			Warning(f"Failed to spawn static mesh actor at row {Row}, column {Col}.");
			continue;
		}

		MeshActor.Tags.Add(n"CalibrationGrid");
		MeshActor.Tags.Add(FName(f"GridRow_{Row}"));
		MeshActor.Tags.Add(FName(f"GridCol_{Col}"));
		MeshActor.SetActorScale3D(FVector(1.0, 1.0, 1.0));

		FJsonObject Entry;
		Entry.SetStringField("name", MeshActor.GetActorNameOrLabel());
		Entry.SetNumberField("row", Row);
		Entry.SetNumberField("column", Col);
		Entry.SetNumberField("x", Location.X);
		Entry.SetNumberField("y", Location.Y);
		Entry.SetNumberField("z", Location.Z);
		SpawnedEntries.AddObject(Entry);
		SpawnedCount += 1;
	}
}

FJsonObject Report;
Report.SetStringField("world", f"{World.GetName()}");
Report.SetNumberField("rows", Rows);
Report.SetNumberField("columns", Columns);
Report.SetNumberField("spacingCm", SpacingCm);
Report.SetNumberField("spawnedCount", SpawnedCount);
Report.SetArrayField("actors", SpawnedEntries);

Log(f"Spawned {SpawnedCount} calibration grid static mesh actors in {World.GetName()}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
