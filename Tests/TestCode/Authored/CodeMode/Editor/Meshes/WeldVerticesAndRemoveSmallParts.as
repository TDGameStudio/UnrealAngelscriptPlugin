/**
 * @version v1
 * @summary Welds split coincident seam edges and strips stray floating geometry islands from scanned photogrammetry meshes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * weld-vertices-and-remove-small-parts
 */
/**
 * @begin weld-vertices-and-remove-small-parts
 * @summary Runs WeldMeshEdges and RemoveSmallComponents on photogrammetry DynamicMesh actors to eliminate floating debris and cracked UV seams.
 * @topic CodeMode
 */
const float64 WeldToleranceCm = 0.01;
const int32 MinComponentTriangles = 48;
const float64 MinComponentAreaCm2 = 12.0;

TArray<AActor> ScanActors;
GetAllActorsOfClassWithTag(FName("PhotogrammetryCleanup"), ScanActors);

FGeometryScriptWeldEdgesOptions WeldOpts;
WeldOpts.Tolerance = WeldToleranceCm;
WeldOpts.bOnlyUniquePairs = true;

FGeometryScriptRemoveSmallComponentOptions PruneOpts;
PruneOpts.MinTriangleCount = MinComponentTriangles;
PruneOpts.MinArea = MinComponentAreaCm2;
PruneOpts.MinVolume = 0.0;

int32 CleanedCount = 0;
int32 TotalRemovedTris = 0;
FJsonArray CleanupEntries;

for (int32 Index = 0; Index < ScanActors.Num(); ++Index)
{
	AActor Actor = ScanActors[Index];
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
	int32 PreVertices = UGeometryScriptLibrary_MeshQueryFunctions::GetVertexCount(DynMesh);
	int32 PreTris = UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(DynMesh);
	int32 PreComponents = UGeometryScriptLibrary_MeshQueryFunctions::GetNumConnectedComponents(DynMesh);

	Actor.Modify();
	UGeometryScriptLibrary_MeshRepairFunctions::WeldMeshEdges(DynMesh, WeldOpts);
	UGeometryScriptLibrary_MeshRepairFunctions::RemoveSmallComponents(DynMesh, PruneOpts);
	UGeometryScriptLibrary_MeshRepairFunctions::CompactMesh(DynMesh);
	DynComp.NotifyMeshUpdated();

	int32 PostVertices = UGeometryScriptLibrary_MeshQueryFunctions::GetVertexCount(DynMesh);
	int32 PostTris = UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(DynMesh);
	int32 PostComponents = UGeometryScriptLibrary_MeshQueryFunctions::GetNumConnectedComponents(DynMesh);
	int32 RemovedTris = PreTris - PostTris;

	TotalRemovedTris += RemovedTris;
	CleanedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("weldedVertices", PreVertices - PostVertices);
	Entry.SetNumberField("removedFloatingComponents", PreComponents - PostComponents);
	Entry.SetNumberField("removedTriangles", RemovedTris);
	CleanupEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedActors", ScanActors.Num());
Report.SetNumberField("cleanedActorCount", CleanedCount);
Report.SetNumberField("totalRemovedTriangles", TotalRemovedTris);
Report.SetArrayField("cleanupResults", CleanupEntries);

UE_LOGFMT(LogAngelscript, Log, "Welded seams and pruned floating debris across {} scanned meshes ({} triangles removed).", CleanedCount, TotalRemovedTris);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
