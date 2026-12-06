/**
 * @version v1
 * @summary Audits static mesh UV channel counts and strips excess trailing UV channels beyond the three-channel project budget.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * audit-and-prune-excess-uv-channels
 */
/**
 * @begin audit-and-prune-excess-uv-channels
 * @summary Inspects LOD0 UV channel counts via UStaticMeshEditorSubsystem and removes trailing channels above index 2.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
if (MeshSubsystem == nullptr)
{
	Throw("UStaticMeshEditorSubsystem is unavailable.");
}

int32 MaxAllowedUvChannels = 3;
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Environment", Assets, true);

FJsonArray PrunedMeshes;
int32 ScannedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	int32 ChannelCount = MeshSubsystem.GetNumUVChannels(StaticMesh, 0);
	if (ChannelCount <= MaxAllowedUvChannels)
	{
		continue;
	}

	StaticMesh.Modify();
	int32 RemovedChannels = 0;
	for (int32 ChannelIdx = ChannelCount - 1; ChannelIdx >= MaxAllowedUvChannels; --ChannelIdx)
	{
		if (MeshSubsystem.RemoveUVChannel(StaticMesh, 0, ChannelIdx))
		{
			RemovedChannels += 1;
		}
	}

	FJsonObject Entry;
	Entry.SetStringField("asset", StaticMesh.GetPathName());
	Entry.SetNumberField("channelsBefore", ChannelCount);
	Entry.SetNumberField("channelsAfter", MeshSubsystem.GetNumUVChannels(StaticMesh, 0));
	Entry.SetNumberField("removedChannels", RemovedChannels);
	PrunedMeshes.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedMeshes", ScannedCount);
Report.SetNumberField("maxAllowedUvChannels", MaxAllowedUvChannels);
Report.SetNumberField("prunedMeshCount", PrunedMeshes.Num());
Report.SetArrayField("prunedMeshes", PrunedMeshes);

Log(f"Pruned excess UV channels on {PrunedMeshes.Num()} of {ScannedCount} static meshes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
