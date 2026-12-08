/**
 * @version v1
 * @summary Repairs static mesh SourceModel lightmap UV generation indices so auto-packed lightmap UVs never overwrite primary texture UV channel 0.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * fix-lightmap-source-and-destination-index
 */
/**
 * @begin fix-lightmap-source-and-destination-index
 * @summary Mutates FMeshBuildSettings::SrcLightmapIndex, DstLightmapIndex, and MinLightmapResolution on GetSourceModel(0) and triggers a mesh rebuild.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Architecture"), Assets, true);

FJsonArray RepairedAssets;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr || StaticMesh.GetNumSourceModels() == 0)
	{
		continue;
	}

	AuditedCount += 1;
	FStaticMeshSourceModel& SourceModel = StaticMesh.GetSourceModel(0);
	FMeshBuildSettings& BuildSettings = SourceModel.BuildSettings;

	bool bInvalidDest = BuildSettings.bGenerateLightmapUVs && BuildSettings.DstLightmapIndex == 0;
	bool bLowMinRes = BuildSettings.bGenerateLightmapUVs && BuildSettings.MinLightmapResolution < 64;

	if (!bInvalidDest && !bLowMinRes)
	{
		continue;
	}

	int32 OldDst = BuildSettings.DstLightmapIndex;
	int32 OldMinRes = BuildSettings.MinLightmapResolution;

	StaticMesh.Modify();
	BuildSettings.SrcLightmapIndex = 0;
	BuildSettings.DstLightmapIndex = 1;
	if (BuildSettings.MinLightmapResolution < 64)
	{
		BuildSettings.MinLightmapResolution = 64;
	}
	StaticMesh.SetLightMapCoordinateIndex(1);
	StaticMesh.Build(false);
	StaticMesh.PostEditChange();

	FJsonObject Entry;
	Entry.SetStringField("asset", StaticMesh.GetPathName());
	Entry.SetNumberField("oldDstIndex", OldDst);
	Entry.SetNumberField("newDstIndex", BuildSettings.DstLightmapIndex);
	Entry.SetNumberField("oldMinLightmapRes", OldMinRes);
	Entry.SetNumberField("newMinLightmapRes", BuildSettings.MinLightmapResolution);
	RepairedAssets.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("repairedCount", RepairedAssets.Num());
Report.SetArrayField("repairedAssets", RepairedAssets);

UE_LOGFMT(LogAngelscript, Log, "Repaired lightmap UV generation indices on {} of {} architectural static meshes.", RepairedAssets.Num(), AuditedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
