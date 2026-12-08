/**
 * @version v1
 * @summary Identifies paper-thin open shell props and thickens them via voxel solidification for clean Lumen distance fields.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * apply-voxelize-solidify-thin-shells
 */
/**
 * @begin apply-voxelize-solidify-thin-shells
 * @summary Finds thin open-shell DynamicMesh actors with near-zero enclosed volume and applies ApplyMeshSolidify with a 128-voxel grid to create closed SDF-ready geometry.
 * @topic CodeMode
 */
const float64 MaxThinShellVolumeCm3 = 50.0;
const int32 VoxelGridResolution = 128;
const float64 WallOffsetCm = 2.0;

TArray<AActor> ShellActors;
GetAllActorsOfClassWithTag(FName("SolidifyThinShell"), ShellActors);

FGeometryScriptSolidifyOptions SolidifyOpts;
SolidifyOpts.GridParameters.GridMethod = EGeometryScriptGridSizingMethod::GridResolution;
SolidifyOpts.GridParameters.GridResolution = VoxelGridResolution;
SolidifyOpts.ExtendBounds = 2.0;
SolidifyOpts.SurfaceSearchSteps = 6;
SolidifyOpts.bSolidAtBoundaries = true;
SolidifyOpts.ThickenShells = WallOffsetCm;

int32 SolidifiedCount = 0;
FJsonArray SolidifiedList;

for (int32 Index = 0; Index < ShellActors.Num(); ++Index)
{
	AActor Actor = ShellActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	UDynamicMeshComponent DynComp = Actor.GetComponentByClass(UDynamicMeshComponent::StaticClass());
	if (DynComp == nullptr || DynComp.GetDynamicMesh() == nullptr)
	{
		continue;
	}

	UDynamicMesh DynMesh = DynComp.GetDynamicMesh();
	int32 OpenLoops = UGeometryScriptLibrary_MeshQueryFunctions::GetNumOpenBorderLoops(DynMesh);
	float64 SurfaceArea = 0.0;
	float64 Volume = 0.0;
	UGeometryScriptLibrary_MeshQueryFunctions::GetMeshVolumeArea(DynMesh, SurfaceArea, Volume);

	if (OpenLoops == 0 && Volume > MaxThinShellVolumeCm3)
	{
		continue;
	}

	Actor.Modify();
	UGeometryScriptLibrary_MeshVoxelFunctions::ApplyMeshSolidify(DynMesh, SolidifyOpts);
	DynComp.NotifyMeshUpdated();

	float64 PostArea = 0.0;
	float64 PostVolume = 0.0;
	UGeometryScriptLibrary_MeshQueryFunctions::GetMeshVolumeArea(DynMesh, PostArea, PostVolume);

	SolidifiedCount += 1;
	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("initialOpenLoops", OpenLoops);
	Entry.SetNumberField("initialVolumeCm3", Volume);
	Entry.SetNumberField("solidifiedVolumeCm3", PostVolume);
	Entry.SetNumberField("resultTriangles", UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(DynMesh));
	SolidifiedList.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("candidateCount", ShellActors.Num());
Report.SetNumberField("voxelGridResolution", VoxelGridResolution);
Report.SetNumberField("solidifiedCount", SolidifiedCount);
Report.SetArrayField("solidifiedMeshes", SolidifiedList);

UE_LOGFMT(LogAngelscript, Log, "Voxel-solidified {} thin-shell assets at {}^3 grid resolution for Lumen SDF cleanliness.", SolidifiedCount, VoxelGridResolution);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
