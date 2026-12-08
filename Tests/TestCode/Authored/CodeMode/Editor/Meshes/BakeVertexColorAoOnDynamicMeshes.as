/**
 * @version v1
 * @summary Bakes raycast per-vertex ambient occlusion into the red vertex color channel of dynamic meshes for dirt-mask shaders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * bake-vertex-color-ao-on-dynamic-meshes
 */
/**
 * @begin bake-vertex-color-ao-on-dynamic-meshes
 * @summary Computes hemispherical vertex ambient occlusion on VertexAOTarget dynamic meshes, writes values into vertex color R, and reports average occlusion.
 * @topic CodeMode
 */
const int32 RaySamplesPerVertex = 64;
const float64 MaxOcclusionDistanceCm = 75.0;

TArray<AActor> AoTargetActors;
GetAllActorsOfClassWithTag(FName("VertexAOTarget"), AoTargetActors);

FGeometryScriptBakeVertexOptions BakeOpts;
BakeOpts.bSplitAtNormalSeams = false;
BakeOpts.bSplitAtUVSeams = false;
BakeOpts.ProjectionDistance = MaxOcclusionDistanceCm;

FGeometryScriptBakeAmbientOcclusionOptions AoOpts;
AoOpts.OcclusionRays = RaySamplesPerVertex;
AoOpts.MaxDistance = MaxOcclusionDistanceCm;
AoOpts.SpreadAngle = 160.0;
AoOpts.BiasAngle = 15.0;

int32 BakedCount = 0;
FJsonArray BakeReports;

for (int32 Index = 0; Index < AoTargetActors.Num(); ++Index)
{
	AActor Actor = AoTargetActors[Index];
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
	int32 VertexCount = UGeometryScriptLibrary_MeshQueryFunctions::GetVertexCount(DynMesh);
	if (VertexCount == 0)
	{
		continue;
	}

	Actor.Modify();
	UGeometryScriptLibrary_MeshBakeFunctions::BakeVertexAmbientOcclusionToChannel(
		DynMesh,
		EGeometryScriptColorChannel::Red,
		BakeOpts,
		AoOpts
	);
	DynComp.NotifyMeshUpdated();

	float64 MeanRedAO = UGeometryScriptLibrary_MeshVertexColorFunctions::ComputeMeanChannelValue(DynMesh, EGeometryScriptColorChannel::Red);
	BakedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("vertexCount", VertexCount);
	Entry.SetNumberField("raySamples", RaySamplesPerVertex);
	Entry.SetNumberField("meanOcclusionR", MeanRedAO);
	BakeReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("candidateCount", AoTargetActors.Num());
Report.SetNumberField("bakedMeshCount", BakedCount);
Report.SetNumberField("raySamplesPerVertex", RaySamplesPerVertex);
Report.SetArrayField("bakedMeshes", BakeReports);

UE_LOGFMT(LogAngelscript, Log, "Baked per-vertex ambient occlusion into red vertex color on {} meshes.", BakedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
