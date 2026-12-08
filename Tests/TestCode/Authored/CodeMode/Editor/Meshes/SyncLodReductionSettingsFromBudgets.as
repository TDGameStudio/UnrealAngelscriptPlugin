/**
 * @version v1
 * @summary Synchronizes FStaticMeshSourceModel::ReductionSettings across LOD1 through LOD3 to enforce silhouette importance, welding threshold, and triangle budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * sync-lod-reduction-settings-from-budgets
 */
/**
 * @begin sync-lod-reduction-settings-from-budgets
 * @summary Updates FMeshReductionSettings on SourceModels 1..3 for hero props so automated mesh reduction preserves silhouettes and shading seams.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment/HeroProps"), Assets, true);

TArray<float> TargetPercents;
TargetPercents.Add(1.0);
TargetPercents.Add(0.5);
TargetPercents.Add(0.25);
TargetPercents.Add(0.12);

FJsonArray UpdatedMeshes;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	int32 NumLods = StaticMesh.GetNumSourceModels();
	if (NumLods < 2)
	{
		continue;
	}

	AuditedCount += 1;
	bool bModified = false;

	for (int32 LodIdx = 1; LodIdx < NumLods && LodIdx < TargetPercents.Num(); ++LodIdx)
	{
		FMeshReductionSettings& Red = StaticMesh.GetSourceModel(LodIdx).ReductionSettings;
		if (Red.PercentTriangles > TargetPercents[LodIdx] + 0.05 || Red.SilhouetteImportance < EMeshFeatureImportance::High)
		{
			if (!bModified)
			{
				StaticMesh.Modify();
				bModified = true;
			}
			Red.PercentTriangles = TargetPercents[LodIdx];
			Red.SilhouetteImportance = EMeshFeatureImportance::High;
			Red.ShadingImportance = EMeshFeatureImportance::Normal;
			Red.WeldingThreshold = 0.1;
			Red.bRecalculateNormals = false;
		}
	}

	if (bModified)
	{
		StaticMesh.Build(false);
		StaticMesh.PostEditChange();

		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetNumberField("lodCount", NumLods);
		UpdatedMeshes.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMultiLodProps", AuditedCount);
Report.SetNumberField("updatedCount", UpdatedMeshes.Num());
Report.SetArrayField("updatedMeshes", UpdatedMeshes);

UE_LOGFMT(LogAngelscript, Log, "Synchronized FMeshReductionSettings on {} of {} hero prop static meshes.", UpdatedMeshes.Num(), AuditedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
