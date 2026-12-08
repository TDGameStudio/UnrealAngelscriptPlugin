/**
 * @version v1
 * @summary Enforces Shared:Clamp sampler mode on all TextureSample expressions inside MD_UI materials to prevent UI atlas edge bleeding.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MaterialEditing
 *
 * enforce-shared-clamp-on-ui-material-textures
 */
/**
 * @begin enforce-shared-clamp-on-ui-material-textures
 * @summary Audits MD_UI materials under /Game/UI and updates TextureSample SamplerSource to SSM_Clamp_WorldGroupSettings before recompiling.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonArray UpdatedUiMaterials;
int32 AuditedUiMaterials = 0;
int32 TotalSamplersUpdated = 0;

for (int32 MatIdx = 0; MatIdx < Assets.Num(); ++MatIdx)
{
	UMaterial Material = Cast<UMaterial>(Assets[MatIdx].GetAsset());
	if (Material == nullptr || Material.MaterialDomain != EMaterialDomain::MD_UI)
	{
		continue;
	}

	AuditedUiMaterials += 1;
	TArray<UMaterialExpression> Expressions = MaterialGraphAudit::GetAllMaterialExpressions(Material);
	int32 UpdatedInMat = 0;

	for (int32 ExprIdx = 0; ExprIdx < Expressions.Num(); ++ExprIdx)
	{
		UMaterialExpressionTextureSample Sample = Cast<UMaterialExpressionTextureSample>(Expressions[ExprIdx]);
		if (Sample == nullptr)
		{
			continue;
		}

		if (Sample.SamplerSource != ESamplerSourceMode::SSM_Clamp_WorldGroupSettings)
		{
			if (UpdatedInMat == 0)
			{
				Material.Modify();
			}
			Sample.Modify();
			Sample.SamplerSource = ESamplerSourceMode::SSM_Clamp_WorldGroupSettings;
			UpdatedInMat += 1;
		}
	}

	if (UpdatedInMat > 0)
	{
		UMaterialEditingLibrary::RecompileMaterial(Material);
		TotalSamplersUpdated += UpdatedInMat;

		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("samplersUpdatedToSharedClamp", UpdatedInMat);
		UpdatedUiMaterials.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedUiMaterials", AuditedUiMaterials);
Report.SetNumberField("updatedMaterialCount", UpdatedUiMaterials.Num());
Report.SetNumberField("totalSamplersUpdated", TotalSamplersUpdated);
Report.SetArrayField("updatedMaterials", UpdatedUiMaterials);

UE_LOGFMT(LogAngelscript, Log, "Enforced Shared:Clamp on {} texture samples across {} UI materials.", TotalSamplersUpdated, UpdatedUiMaterials.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
