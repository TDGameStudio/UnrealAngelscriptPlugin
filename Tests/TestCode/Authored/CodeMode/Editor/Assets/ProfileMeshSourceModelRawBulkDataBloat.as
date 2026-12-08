/**
 * @version v1
 * @summary Inspects FStaticMeshSourceModel raw mesh-description bulk-data payloads across environment static meshes to identify oversized multi-LOD source storage bloat.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BulkData
 *
 * profile-mesh-source-model-raw-bulk-data-bloat
 */
/**
 * @begin profile-mesh-source-model-raw-bulk-data-bloat
 * @summary Sums FStaticMeshSourceModel raw mesh bulk-data bytes across all LODs of /Game/Environment static meshes and flags meshes exceeding 24 MB of source geometry.
 * @topic CodeMode
 */
const int64 SourceMeshBudgetBytes = 24 * 1024 * 1024;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

FJsonArray BloatedMeshes;
int32 AuditedMeshes = 0;
int64 TotalRawMeshBytes = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("StaticMesh"))
	{
		continue;
	}

	UStaticMesh Mesh = cast<UStaticMesh>(Assets[Index].GetAsset());
	if (Mesh == nullptr)
	{
		continue;
	}
	AuditedMeshes += 1;

	int32 NumSourceModels = Mesh.GetNumSourceModels();
	int64 MeshBulkBytes = 0;
	int32 CustomSourceLodCount = 0;

	for (int32 LodIdx = 0; LodIdx < NumSourceModels; ++LodIdx)
	{
		if (Mesh.IsMeshDescriptionValid(LodIdx))
		{
			int64 LodBulkSize = Mesh.GetMeshDescriptionBulkDataSize(LodIdx);
			MeshBulkBytes += LodBulkSize;
			if (LodIdx > 0 && LodBulkSize > 0)
			{
				CustomSourceLodCount += 1;
			}
		}
	}

	TotalRawMeshBytes += MeshBulkBytes;
	if (MeshBulkBytes > SourceMeshBudgetBytes)
	{
		FJsonObject Item;
		Item.SetStringField("meshPath", Mesh.GetPathName());
		Item.SetNumberField("sourceModelCount", NumSourceModels);
		Item.SetNumberField("customHigherLodBulkCount", CustomSourceLodCount);
		Item.SetNumberField("totalSourceBulkMB", float64(MeshBulkBytes) / (1024.0 * 1024.0));
		Item.SetBoolField("naniteEnabled", Mesh.IsNaniteEnabled());
		BloatedMeshes.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedStaticMeshes", AuditedMeshes);
Report.SetNumberField("totalSourceBulkMB", float64(TotalRawMeshBytes) / (1024.0 * 1024.0));
Report.SetNumberField("budgetMB", float64(SourceMeshBudgetBytes) / (1024.0 * 1024.0));
Report.SetNumberField("bloatedMeshCount", BloatedMeshes.Num());
Report.SetArrayField("bloatedMeshes", BloatedMeshes);

if (BloatedMeshes.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "StaticMesh source bulk audit flagged {} meshes exceeding 24 MB of raw MeshDescription bulk data.", BloatedMeshes.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} environment static meshes stay within the 24 MB source bulk-data budget.", AuditedMeshes);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
