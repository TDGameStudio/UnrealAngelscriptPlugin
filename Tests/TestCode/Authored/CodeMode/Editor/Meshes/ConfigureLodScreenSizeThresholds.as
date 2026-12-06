/**
 * @version v1
 * @summary Applies monotonic screen-size transition thresholds to multi-LOD static meshes whose current LOD curves are out of order or too aggressive.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * configure-lod-screen-size-thresholds
 */
/**
 * @begin configure-lod-screen-size-thresholds
 * @summary Validates existing LOD screen sizes and enforces a clean descending curve via UStaticMeshEditorSubsystem::SetLodScreenSizes.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
if (MeshSubsystem == nullptr)
{
	Throw("UStaticMeshEditorSubsystem is unavailable.");
}

TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Environment/HeroProps", Assets, true);

FJsonArray UpdatedMeshes;
int32 CheckedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	int32 LodCount = MeshSubsystem.GetLodCount(StaticMesh);
	if (LodCount < 2)
	{
		continue;
	}

	CheckedCount += 1;
	TArray<float> CurrentSizes = MeshSubsystem.GetLodScreenSizes(StaticMesh);
	bool bNeedsFix = CurrentSizes.Num() != LodCount;

	for (int32 LodIdx = 1; LodIdx < CurrentSizes.Num(); ++LodIdx)
	{
		if (CurrentSizes[LodIdx] >= CurrentSizes[LodIdx - 1] || CurrentSizes[LodIdx] <= 0.005)
		{
			bNeedsFix = true;
		}
	}

	if (!bNeedsFix)
	{
		continue;
	}

	TArray<float> NormalizedSizes;
	NormalizedSizes.Add(1.0);
	float StepSize = 0.55;
	for (int32 LodIdx = 1; LodIdx < LodCount; ++LodIdx)
	{
		NormalizedSizes.Add(StepSize);
		StepSize *= 0.45;
	}

	StaticMesh.Modify();
	bool bOk = MeshSubsystem.SetLodScreenSizes(StaticMesh, NormalizedSizes);

	FJsonObject Entry;
	Entry.SetStringField("asset", StaticMesh.GetPathName());
	Entry.SetNumberField("lodCount", LodCount);
	Entry.SetBoolField("updated", bOk);
	UpdatedMeshes.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("checkedMultiLodMeshes", CheckedCount);
Report.SetNumberField("normalizedCount", UpdatedMeshes.Num());
Report.SetArrayField("updatedMeshes", UpdatedMeshes);

Log(f"Normalized LOD screen-size curves on {UpdatedMeshes.Num()} of {CheckedCount} hero prop meshes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
