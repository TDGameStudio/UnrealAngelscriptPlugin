/**
 * @version v1
 * @summary Generates non-overlapping lightmap UV charts in UV channel 1 via XAtlas and repacks islands with gutter padding.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * auto-unwrap-dynamic-mesh-lightmap-uv-channel
 */
/**
 * @begin auto-unwrap-dynamic-mesh-lightmap-uv-channel
 * @summary Runs AutoGenerateXAtlasMeshUVs and RepackMeshUVs on architectural meshes missing a clean UV1 lightmap channel and logs chart packing coverage.
 * @topic CodeMode
 */
const int32 LightmapUVChannel = 1;
const int32 TargetLightmapRes = 256;
const float64 MinUVCoverageRatio = 0.55;

TArray<FAssetData> ArchAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Architecture/Modular"), ArchAssets, true);

FGeometryScriptCopyMeshFromAssetOptions ReadOpts;
ReadOpts.bApplyBuildSettings = true;

FGeometryScriptMeshReadLOD ReadLod;
ReadLod.LODType = EGeometryScriptLODType::SourceModel;
ReadLod.LODIndex = 0;

FGeometryScriptXAtlasOptions XAtlasOpts;
XAtlasOpts.MaxIterations = 2;

FGeometryScriptRepackUVsOptions RepackOpts;
RepackOpts.TargetImageWidth = TargetLightmapRes;
RepackOpts.bOptimizeIslandRotation = true;

int32 UnwrappedCount = 0;
int32 LowCoverageWarnings = 0;
FJsonArray UnwrapList;

for (int32 Index = 0; Index < ArchAssets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(ArchAssets[Index].GetAsset());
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

	int32 NumUVSets = UGeometryScriptLibrary_MeshUVFunctions::GetNumUVSets(WorkMesh);
	if (NumUVSets <= LightmapUVChannel)
	{
		UGeometryScriptLibrary_MeshUVFunctions::SetNumUVSets(WorkMesh, LightmapUVChannel + 1);
	}

	UGeometryScriptLibrary_MeshUVFunctions::AutoGenerateXAtlasMeshUVs(WorkMesh, LightmapUVChannel, XAtlasOpts);
	UGeometryScriptLibrary_MeshUVFunctions::RepackMeshUVs(WorkMesh, LightmapUVChannel, RepackOpts);

	float64 CoverageRatio = UGeometryScriptLibrary_MeshUVFunctions::GetUVSetCoverageRatio(WorkMesh, LightmapUVChannel);
	if (CoverageRatio < MinUVCoverageRatio)
	{
		LowCoverageWarnings += 1;
		UE_LOGFMT(LogAngelscript, Warning, "{} lightmap UV1 coverage {} is below {}.", StaticMesh.GetName(), CoverageRatio, MinUVCoverageRatio);
	}

	UnwrappedCount += 1;
	FJsonObject Entry;
	Entry.SetStringField("assetPath", StaticMesh.GetPathName());
	Entry.SetNumberField("previousUVSets", NumUVSets);
	Entry.SetNumberField("targetLightmapRes", TargetLightmapRes);
	Entry.SetNumberField("uvCoverageRatio", CoverageRatio);
	UnwrapList.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", ArchAssets.Num());
Report.SetNumberField("unwrappedCount", UnwrappedCount);
Report.SetNumberField("lowCoverageWarnings", LowCoverageWarnings);
Report.SetArrayField("unwrappedMeshes", UnwrapList);

UE_LOGFMT(LogAngelscript, Log, "Generated XAtlas lightmap UV1 on {} modular meshes ({} low-coverage warnings).", UnwrappedCount, LowCoverageWarnings);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
