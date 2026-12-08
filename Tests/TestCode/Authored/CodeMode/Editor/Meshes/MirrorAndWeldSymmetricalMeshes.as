/**
 * @version v1
 * @summary Mirrors symmetrical hero prop meshes across their local symmetry plane with centerline seam welding and watertight verification.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * mirror-and-weld-symmetrical-meshes
 */
/**
 * @begin mirror-and-weld-symmetrical-meshes
 * @summary Applies ApplyMeshMirror along the local Y=0 plane on tagged SymmetricalProp actors, welds centerline vertices, and checks open border counts.
 * @topic CodeMode
 */
TArray<AActor> MirrorActors;
GetAllActorsOfClassWithTag(FName("SymmetricalProp"), MirrorActors);

FTransform MirrorPlaneFrame;
MirrorPlaneFrame.SetLocation(FVector::ZeroVector);
MirrorPlaneFrame.SetRotation(FRotator(0.0, 0.0, 90.0).Quaternion());

FGeometryScriptMeshMirrorOptions MirrorOpts;
MirrorOpts.bApplyPlaneCut = true;
MirrorOpts.bFlipCutSide = false;
MirrorOpts.bWeldAlongPlane = true;

int32 MirroredCount = 0;
int32 SeamGapWarnings = 0;
FJsonArray MirroredResults;

for (int32 Index = 0; Index < MirrorActors.Num(); ++Index)
{
	AActor Actor = MirrorActors[Index];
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
	int32 PreTris = UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(DynMesh);

	Actor.Modify();
	UGeometryScriptLibrary_MeshModelingFunctions::ApplyMeshMirror(DynMesh, MirrorPlaneFrame, MirrorOpts);
	DynComp.NotifyMeshUpdated();

	int32 PostTris = UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(DynMesh);
	int32 OpenLoops = UGeometryScriptLibrary_MeshQueryFunctions::GetNumOpenBorderLoops(DynMesh);
	if (OpenLoops > 0)
	{
		SeamGapWarnings += 1;
		UE_LOGFMT(LogAngelscript, Warning, "{} has {} open boundary loops after mirror-and-weld.", Actor.GetActorNameOrLabel(), OpenLoops);
	}

	MirroredCount += 1;
	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("preTriangles", PreTris);
	Entry.SetNumberField("postTriangles", PostTris);
	Entry.SetNumberField("openBorderLoopsAfterWeld", OpenLoops);
	MirroredResults.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("candidateCount", MirrorActors.Num());
Report.SetNumberField("mirroredCount", MirroredCount);
Report.SetNumberField("seamGapWarnings", SeamGapWarnings);
Report.SetArrayField("mirroredActors", MirroredResults);

UE_LOGFMT(LogAngelscript, Log, "Mirrored and welded {} symmetrical props ({} with open seam warnings).", MirroredCount, SeamGapWarnings);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
