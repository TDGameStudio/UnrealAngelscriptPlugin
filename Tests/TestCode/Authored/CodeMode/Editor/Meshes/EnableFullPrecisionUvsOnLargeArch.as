/**
 * @version v1
 * @summary Enables full-precision UVs and high-precision tangent basis across all LOD source models for large architectural meshes exceeding ten meters.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * enable-full-precision-uvs-on-large-arch
 */
/**
 * @begin enable-full-precision-uvs-on-large-arch
 * @summary Iterates every FStaticMeshSourceModel on large architecture assets and enables bUseFullPrecisionUVs and bUseHighPrecisionTangentBasis to prevent half-float UV jitter.
 * @topic CodeMode
 */
TArray<FAssetData> ArchAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Architecture"), ArchAssets, true);

FJsonArray UpgradedMeshes;
float LargeExtentThresholdCm = 1000.0;

for (int32 Index = 0; Index < ArchAssets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(ArchAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	FVector BoxExtent = StaticMesh.GetBounds().BoxExtent;
	float MaxExtent = FMath::Max(BoxExtent.X, FMath::Max(BoxExtent.Y, BoxExtent.Z));
	if (MaxExtent < LargeExtentThresholdCm)
	{
		continue;
	}

	int32 NumSourceModels = StaticMesh.GetNumSourceModels();
	int32 UpdatedLods = 0;

	for (int32 LodIdx = 0; LodIdx < NumSourceModels; ++LodIdx)
	{
		FMeshBuildSettings& Settings = StaticMesh.GetSourceModel(LodIdx).BuildSettings;
		if (!Settings.bUseFullPrecisionUVs || !Settings.bUseHighPrecisionTangentBasis)
		{
			if (UpdatedLods == 0)
			{
				StaticMesh.Modify();
			}
			Settings.bUseFullPrecisionUVs = true;
			Settings.bUseHighPrecisionTangentBasis = true;
			UpdatedLods += 1;
		}
	}

	if (UpdatedLods > 0)
	{
		StaticMesh.Build(false);
		StaticMesh.PostEditChange();

		FJsonObject Entry;
		Entry.SetStringField("asset", StaticMesh.GetPathName());
		Entry.SetNumberField("maxExtentCm", MaxExtent);
		Entry.SetNumberField("updatedLodCount", UpdatedLods);
		UpgradedMeshes.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("extentThresholdCm", LargeExtentThresholdCm);
Report.SetNumberField("upgradedMeshCount", UpgradedMeshes.Num());
Report.SetArrayField("upgradedMeshes", UpgradedMeshes);

UE_LOGFMT(LogAngelscript, Log, "Enabled full-precision UVs and tangents on {} large architecture static meshes.", UpgradedMeshes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
