/**
 * @version v1
 * @summary Detects thin architectural wall meshes in the active level whose world-space thickness falls below the Lumen SDF light-leak threshold.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * detect-thin-walls-causing-lumen-light-leaks
 */
/**
 * @begin detect-thin-walls-causing-lumen-light-leaks
 * @summary Evaluates world-space bounding box extents of level static meshes to flag large planar walls thinner than 15 cm.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

float32 MinWallThicknessCm = 15.0f;
float32 MinWallSpanCm = 180.0f;

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray ThinWallCandidates;
int32 InspectedCount = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	UStaticMeshComponent MeshComp = Actor.StaticMeshComponent;
	if (MeshComp == nullptr || MeshComp.StaticMesh == nullptr)
	{
		continue;
	}

	InspectedCount += 1;
	FVector Extent = MeshComp.Bounds.BoxExtent;
	float32 SizeX = Extent.X * 2.0f;
	float32 SizeY = Extent.Y * 2.0f;
	float32 SizeZ = Extent.Z * 2.0f;

	float32 MinDim = Math::Min(SizeX, Math::Min(SizeY, SizeZ));
	float32 MaxDim = Math::Max(SizeX, Math::Max(SizeY, SizeZ));

	if (MinDim > 0.1f && MinDim < MinWallThicknessCm && MaxDim >= MinWallSpanCm)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetStringField("meshPath", MeshComp.StaticMesh.GetPathName());
		Entry.SetNumberField("minThicknessCm", MinDim);
		Entry.SetNumberField("maxSpanCm", MaxDim);
		Entry.SetNumberField("aspectRatio", MaxDim / MinDim);
		ThinWallCandidates.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedStaticMeshActors", InspectedCount);
Report.SetNumberField("minWallThicknessThresholdCm", MinWallThicknessCm);
Report.SetNumberField("thinWallCount", ThinWallCandidates.Num());
Report.SetArrayField("thinWallCandidates", ThinWallCandidates);

if (ThinWallCandidates.Num() > 0)
{
	Warning(f"Detected {ThinWallCandidates.Num()} thin architectural meshes below {MinWallThicknessCm} cm that risk Lumen GI light leaks.");
}
else
{
	Log(f"All {InspectedCount} static mesh actors met the {MinWallThicknessCm} cm minimum thickness guideline for Lumen.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
