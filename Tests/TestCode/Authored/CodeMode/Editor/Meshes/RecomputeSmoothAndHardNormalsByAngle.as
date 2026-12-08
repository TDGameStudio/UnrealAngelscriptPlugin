/**
 * @version v1
 * @summary Recomputes split smooth and hard vertex normals using a crease angle threshold and flags invalid zero-length normals.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * recompute-smooth-and-hard-normals-by-angle
 */
/**
 * @begin recompute-smooth-and-hard-normals-by-angle
 * @summary Runs ComputeSplitNormals at 38 degrees on HardSurface dynamic meshes and validates zero NaN or degenerate normal vectors afterward.
 * @topic CodeMode
 */
const float64 CreaseAngleDegrees = 38.0;

TArray<AActor> HardSurfaceActors;
GetAllActorsOfClassWithTag(FName("HardSurface"), HardSurfaceActors);

FGeometryScriptSplitNormalsOptions SplitOpts;
SplitOpts.bSplitByOpeningAngle = true;
SplitOpts.OpeningAngleDeg = CreaseAngleDegrees;
SplitOpts.bSplitBySharpPolygroup = true;

FGeometryScriptCalculateNormalsOptions CalcOpts;
CalcOpts.bAngleWeighted = true;
CalcOpts.bAreaWeighted = true;

int32 RecomputedCount = 0;
int32 InvalidNormalMeshes = 0;
FJsonArray NormalReports;

for (int32 Index = 0; Index < HardSurfaceActors.Num(); ++Index)
{
	AActor Actor = HardSurfaceActors[Index];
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
	Actor.Modify();

	UGeometryScriptLibrary_MeshNormalsFunctions::ComputeSplitNormals(DynMesh, SplitOpts, CalcOpts);
	int32 InvalidNormals = UGeometryScriptLibrary_MeshNormalsFunctions::CountInvalidNormals(DynMesh);
	if (InvalidNormals > 0)
	{
		InvalidNormalMeshes += 1;
		UE_LOGFMT(LogAngelscript, Warning, "{} has {} degenerate or NaN normals after recomputation.", Actor.GetActorNameOrLabel(), InvalidNormals);
	}

	DynComp.NotifyMeshUpdated();
	RecomputedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("creaseAngleDeg", CreaseAngleDegrees);
	Entry.SetNumberField("triangleCount", UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(DynMesh));
	Entry.SetNumberField("invalidNormalCount", InvalidNormals);
	NormalReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("candidateActors", HardSurfaceActors.Num());
Report.SetNumberField("recomputedCount", RecomputedCount);
Report.SetNumberField("invalidNormalMeshes", InvalidNormalMeshes);
Report.SetArrayField("meshNormalReports", NormalReports);

UE_LOGFMT(LogAngelscript, Log, "Recomputed split normals at {} deg on {} hard-surface meshes ({} with invalid normals).", CreaseAngleDegrees, RecomputedCount, InvalidNormalMeshes);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
