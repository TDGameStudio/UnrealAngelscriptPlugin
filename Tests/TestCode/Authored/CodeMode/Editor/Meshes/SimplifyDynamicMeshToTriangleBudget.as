/**
 * @version v1
 * @summary Simplifies high-poly static mesh assets via GeometryScript to meet a target triangle budget and reports Hausdorff deviation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * simplify-dynamic-mesh-to-triangle-budget
 */
/**
 * @begin simplify-dynamic-mesh-to-triangle-budget
 * @summary Copies candidate StaticMesh LOD0 assets into a UDynamicMesh, runs ApplySimplifyToTriangleCount, and writes back simplified geometry within error tolerance.
 * @topic CodeMode
 */
const int32 TargetTriangleBudget = 6000;
const float64 MaxAllowedDeviationCm = 1.25;

TArray<FAssetData> MeshAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment/Props"), MeshAssets, true);

FGeometryScriptCopyMeshFromAssetOptions ReadOpts;
ReadOpts.bApplyBuildSettings = true;
ReadOpts.bRequestTangents = true;

FGeometryScriptMeshReadLOD ReadLod;
ReadLod.LODType = EGeometryScriptLODType::SourceModel;
ReadLod.LODIndex = 0;

FGeometryScriptSimplifyMeshOptions SimplifyOpts;
SimplifyOpts.Method = EGeometryScriptRemoveMeshSimplificationType::StandardQEM;
SimplifyOpts.bAutoCompact = true;
SimplifyOpts.bAllowSeamCollapse = false;

FGeometryScriptCopyMeshToAssetOptions WriteOpts;
WriteOpts.bReplaceMaterials = false;
WriteOpts.bEmitTransaction = true;
WriteOpts.bDeferMeshPostEditChange = false;

FGeometryScriptMeshWriteLOD WriteLod;
WriteLod.bWriteHiResSource = false;
WriteLod.LODIndex = 1;

int32 ProcessedCount = 0;
int32 SkippedDeviationCount = 0;
FJsonArray SimplifiedList;

for (int32 Index = 0; Index < MeshAssets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(MeshAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	UDynamicMesh SourceMesh = UGeometryScriptLibrary_CreateNewAssetFunctions::CreateTransientDynamicMesh();
	UDynamicMesh WorkMesh = UGeometryScriptLibrary_CreateNewAssetFunctions::CreateTransientDynamicMesh();
	EGeometryScriptOutcomePins Outcome;

	UGeometryScriptLibrary_StaticMeshFunctions::CopyMeshFromStaticMesh(StaticMesh, SourceMesh, ReadOpts, ReadLod, Outcome);
	if (Outcome != EGeometryScriptOutcomePins::Success)
	{
		continue;
	}

	int32 OriginalTris = UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(SourceMesh);
	if (OriginalTris <= TargetTriangleBudget)
	{
		continue;
	}

	UGeometryScriptLibrary_MeshBasicEditFunctions::CopyMeshToMesh(SourceMesh, WorkMesh);
	UGeometryScriptLibrary_MeshSimplificationFunctions::ApplySimplifyToTriangleCount(WorkMesh, TargetTriangleBudget, SimplifyOpts);

	int32 ReducedTris = UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(WorkMesh);
	float64 MaxErrorCm = UGeometryScriptLibrary_MeshComparisonFunctions::MeasureDistancesBetweenMeshes(SourceMesh, WorkMesh);

	if (MaxErrorCm > MaxAllowedDeviationCm)
	{
		SkippedDeviationCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "Skipped {} because simplification error {} cm exceeds {} cm.", StaticMesh.GetName(), MaxErrorCm, MaxAllowedDeviationCm);
		continue;
	}

	UGeometryScriptLibrary_StaticMeshFunctions::CopyMeshToStaticMesh(WorkMesh, StaticMesh, WriteOpts, WriteLod, Outcome);
	if (Outcome == EGeometryScriptOutcomePins::Success)
	{
		ProcessedCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("assetPath", StaticMesh.GetPathName());
		Entry.SetNumberField("originalTriangles", OriginalTris);
		Entry.SetNumberField("simplifiedTriangles", ReducedTris);
		Entry.SetNumberField("maxDeviationCm", MaxErrorCm);
		SimplifiedList.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", MeshAssets.Num());
Report.SetNumberField("targetTriangleBudget", TargetTriangleBudget);
Report.SetNumberField("simplifiedCount", ProcessedCount);
Report.SetNumberField("skippedDeviationCount", SkippedDeviationCount);
Report.SetArrayField("simplifiedMeshes", SimplifiedList);

UE_LOGFMT(LogAngelscript, Log, "Simplified {} prop meshes to LOD1 budget {} tris ({} rejected for deviation).", ProcessedCount, TargetTriangleBudget, SkippedDeviationCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
