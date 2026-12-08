/**
 * @version v1
 * @summary Computes surface area, enclosed volume, and triangle-per-square-meter density to flag over-tessellated small clutter props.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * compute-dynamic-mesh-area-and-density
 */
/**
 * @begin compute-dynamic-mesh-area-and-density
 * @summary Evaluates GetMeshVolumeArea across clutter StaticMesh assets and flags meshes whose triangle density exceeds 25000 triangles per square meter.
 * @topic CodeMode
 */
const float64 MaxTrianglesPerSqMeter = 25000.0;

TArray<FAssetData> ClutterAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Props/Clutter"), ClutterAssets, true);

FGeometryScriptCopyMeshFromAssetOptions ReadOpts;
ReadOpts.bApplyBuildSettings = true;

FGeometryScriptMeshReadLOD ReadLod;
ReadLod.LODType = EGeometryScriptLODType::SourceModel;
ReadLod.LODIndex = 0;

int32 AuditedCount = 0;
int32 OverTessellatedCount = 0;
FJsonArray DensityOutliers;

for (int32 Index = 0; Index < ClutterAssets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(ClutterAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	UDynamicMesh WorkMesh = UGeometryScriptLibrary_CreateNewAssetFunctions::CreateTransientDynamicMesh();
	EGeometryScriptOutcomePins Outcome;
	UGeometryScriptLibrary_StaticMeshFunctions::CopyMeshFromStaticMesh(StaticMesh, WorkMesh, ReadOpts, ReadLod, Outcome);
	if (Outcome != EGeometryScriptOutcomePins::Success)
	{
		continue;
	}

	AuditedCount += 1;
	int32 TriCount = UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(WorkMesh);
	float64 AreaCm2 = 0.0;
	float64 VolumeCm3 = 0.0;
	UGeometryScriptLibrary_MeshQueryFunctions::GetMeshVolumeArea(WorkMesh, AreaCm2, VolumeCm3);

	float64 AreaSqMeters = AreaCm2 / 10000.0;
	if (AreaSqMeters <= 0.0001)
	{
		continue;
	}

	float64 TrisPerSqMeter = float64(TriCount) / AreaSqMeters;
	if (TrisPerSqMeter > MaxTrianglesPerSqMeter)
	{
		OverTessellatedCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "{} density {} tris/m2 exceeds clutter budget {}.", StaticMesh.GetName(), TrisPerSqMeter, MaxTrianglesPerSqMeter);

		FJsonObject Entry;
		Entry.SetStringField("assetPath", StaticMesh.GetPathName());
		Entry.SetNumberField("triangleCount", TriCount);
		Entry.SetNumberField("surfaceAreaSqMeters", AreaSqMeters);
		Entry.SetNumberField("volumeCm3", VolumeCm3);
		Entry.SetNumberField("trianglesPerSqMeter", TrisPerSqMeter);
		DensityOutliers.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshCount", AuditedCount);
Report.SetNumberField("maxTrianglesPerSqMeter", MaxTrianglesPerSqMeter);
Report.SetNumberField("overTessellatedCount", OverTessellatedCount);
Report.SetArrayField("densityOutliers", DensityOutliers);

UE_LOGFMT(LogAngelscript, Log, "Audited triangle density on {} clutter meshes; flagged {} over-tessellated assets.", AuditedCount, OverTessellatedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
