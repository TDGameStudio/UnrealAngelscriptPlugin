/**
 * @version v1
 * @summary Applies isotropic uniform remeshing to dynamic meshes with sliver triangles to standardize edge lengths for vertex deformation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * remesh-dynamic-mesh-uniform-edge-length
 */
/**
 * @begin remesh-dynamic-mesh-uniform-edge-length
 * @summary Evaluates sliver triangle ratios on tagged sculpt meshes and applies ApplyUniformRemesh while preserving sharp feature creases.
 * @topic CodeMode
 */
const float64 TargetEdgeLengthCm = 8.0;
const float64 MaxSliverRatioThreshold = 0.12;

TArray<AActor> SculptActors;
GetAllActorsOfClassWithTag(FName("UniformRemeshTarget"), SculptActors);

FGeometryScriptRemeshOptions RemeshOpts;
RemeshOpts.bDiscardAttributes = false;
RemeshOpts.bReprojectToInputMesh = true;
RemeshOpts.SmoothingRate = 0.25;
RemeshOpts.RemeshIterations = 12;
RemeshOpts.bAllowFlips = true;
RemeshOpts.bAllowSplits = true;
RemeshOpts.bAllowCollapses = true;
RemeshOpts.MeshBoundaryConstraint = EGeometryScriptRemeshEdgeConstraintType::Fixed;
RemeshOpts.GroupBoundaryConstraint = EGeometryScriptRemeshEdgeConstraintType::Refine;

FGeometryScriptUniformRemeshOptions UniformOpts;
UniformOpts.TargetType = EGeometryScriptUniformRemeshTargetType::TargetEdgeLength;
UniformOpts.TargetEdgeLength = TargetEdgeLengthCm;

int32 RemeshedCount = 0;
FJsonArray RemeshedEntries;

for (int32 Index = 0; Index < SculptActors.Num(); ++Index)
{
	AActor Actor = SculptActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	UDynamicMeshComponent DynComp = Actor.GetComponentByClass(UDynamicMeshComponent::StaticClass());
	if (DynComp == nullptr)
	{
		continue;
	}

	UDynamicMesh DynMesh = DynComp.GetDynamicMesh();
	if (DynMesh == nullptr)
	{
		continue;
	}

	int32 PreTris = UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(DynMesh);
	int32 SliverCount = UGeometryScriptLibrary_MeshQueryFunctions::CountSliverTriangles(DynMesh, 10.0);
	float64 SliverRatio = PreTris > 0 ? float64(SliverCount) / float64(PreTris) : 0.0;

	if (SliverRatio < MaxSliverRatioThreshold)
	{
		continue;
	}

	Actor.Modify();
	UGeometryScriptLibrary_MeshRemeshFunctions::ApplyUniformRemesh(DynMesh, RemeshOpts, UniformOpts);
	int32 PostTris = UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(DynMesh);
	int32 RemainingSlivers = UGeometryScriptLibrary_MeshQueryFunctions::CountSliverTriangles(DynMesh, 10.0);
	DynComp.NotifyMeshUpdated();

	RemeshedCount += 1;
	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("preTriangles", PreTris);
	Entry.SetNumberField("postTriangles", PostTris);
	Entry.SetNumberField("preSliverCount", SliverCount);
	Entry.SetNumberField("postSliverCount", RemainingSlivers);
	RemeshedEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("candidateActors", SculptActors.Num());
Report.SetNumberField("targetEdgeLengthCm", TargetEdgeLengthCm);
Report.SetNumberField("remeshedCount", RemeshedCount);
Report.SetArrayField("remeshedActors", RemeshedEntries);

UE_LOGFMT(LogAngelscript, Log, "Uniformly remeshed {} dynamic mesh actors to {} cm edge length.", RemeshedCount, TargetEdgeLengthCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
