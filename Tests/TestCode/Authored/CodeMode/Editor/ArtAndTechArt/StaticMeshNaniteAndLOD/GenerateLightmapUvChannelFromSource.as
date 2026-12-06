/**
 * @version v1
 * @summary Ensures architectural static meshes have a dedicated second UV channel for baked lightmaps by adding and projecting UV channel 1 when missing.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * generate-lightmap-uv-channel-from-source
 */
/**
 * @begin generate-lightmap-uv-channel-from-source
 * @summary Detects static meshes under /Game/Architecture with only one UV channel, appends channel 1, and generates a box projection via UStaticMeshEditorSubsystem.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
if (MeshSubsystem == nullptr)
{
	Throw("UStaticMeshEditorSubsystem is unavailable.");
}

TArray<FAssetData> ArchAssets;
AssetRegistry::GetAssetsByPath(n"/Game/Architecture", ArchAssets, true);

FJsonArray UpdatedAssets;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < ArchAssets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(ArchAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	int32 UvCount = MeshSubsystem.GetNumUVChannels(StaticMesh, 0);
	if (UvCount >= 2)
	{
		continue;
	}

	StaticMesh.Modify();
	bool bAdded = MeshSubsystem.AddUVChannel(StaticMesh, 0);
	bool bProjected = false;
	if (bAdded)
	{
		FVector BoundsExtent = StaticMesh.GetBounds().BoxExtent * 2.0;
		bProjected = MeshSubsystem.GenerateBoxUVChannel(StaticMesh, 0, 1, FVector::ZeroVector, FRotator::ZeroRotator, BoundsExtent);
	}

	FJsonObject Entry;
	Entry.SetStringField("asset", StaticMesh.GetPathName());
	Entry.SetBoolField("channelAdded", bAdded);
	Entry.SetBoolField("boxProjected", bProjected);
	Entry.SetNumberField("finalUvChannels", MeshSubsystem.GetNumUVChannels(StaticMesh, 0));
	UpdatedAssets.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("auditedArchitectureMeshes", AuditedCount);
Report.SetNumberField("updatedCount", UpdatedAssets.Num());
Report.SetArrayField("updatedAssets", UpdatedAssets);

Log(f"Added and projected lightmap UV channel 1 on {UpdatedAssets.Num()} of {AuditedCount} architecture meshes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
