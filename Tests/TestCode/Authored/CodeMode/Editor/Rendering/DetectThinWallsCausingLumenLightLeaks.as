/**
 * @version v1
 * @summary Detects thin architectural wall meshes in the active level whose world-space thickness falls below the Lumen SDF light-leak threshold.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-thin-walls-causing-lumen-light-leaks
 */
/**
 * @begin detect-thin-walls-causing-lumen-light-leaks
 * @summary Evaluates world-space bounding box extents of level static meshes to flag large planar walls thinner than 15 cm.
 * @topic CodeMode
 */
const float MinWallThicknessCm = 12.0f;

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray ThinWalls;
for (int32 Idx = 0; Idx < MeshActors.Num(); ++Idx)
{
	AStaticMeshActor Actor = MeshActors[Idx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Actor.GetActorBounds(false, Origin, Extent);
	float SizeX = Extent.X * 2.0f;
	float SizeY = Extent.Y * 2.0f;
	float SizeZ = Extent.Z * 2.0f;

	float MinDim = SizeX < SizeY ? SizeX : SizeY;
	if (SizeZ < MinDim) { MinDim = SizeZ; }
	float MaxDim = SizeX > SizeY ? SizeX : SizeY;
	if (SizeZ > MaxDim) { MaxDim = SizeZ; }

	if (MinDim > 0.1f && MinDim < MinWallThicknessCm && MaxDim > 200.0f)
	{
		FJsonObject Item;
		Item.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Item.SetNumberField("minThicknessCm", MinDim);
		Item.SetNumberField("maxSpanCm", MaxDim);
		ThinWalls.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", MeshActors.Num());
Report.SetNumberField("thinWallCount", ThinWalls.Num());
Report.SetArrayField("thinWalls", ThinWalls);

UE_LOGFMT(LogAngelscript, Log, "Detected {} thin wall static meshes (< {} cm) with Lumen light-leak risk.", ThinWalls.Num(), MinWallThicknessCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
