/**
 * @version v1
 * @summary Detects duplicate TextureSample nodes referencing the same texture asset and switches them to Shared:Wrap samplers to save sampler slots.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MaterialEditing
 *
 * deduplicate-tex-samples-to-shared-wrap-sampler
 */
/**
 * @begin deduplicate-tex-samples-to-shared-wrap-sampler
 * @summary Audits all TextureSample nodes per material for duplicate UTexture references and converts non-shared samplers to SSM_Wrap_WorldGroupSettings.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials"), Assets, true);

FJsonArray UpdatedMaterials;
int32 TotalSamplersConverted = 0;
int32 DuplicateTextureGroups = 0;

for (int32 MatIdx = 0; MatIdx < Assets.Num(); ++MatIdx)
{
	UMaterial Material = Cast<UMaterial>(Assets[MatIdx].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	TArray<UMaterialExpression> Expressions = MaterialGraphAudit::GetAllMaterialExpressions(Material);
	TMap<FString, int32> TextureUseCounts;
	TArray<UMaterialExpressionTextureSample> SampleNodes;

	for (int32 ExprIdx = 0; ExprIdx < Expressions.Num(); ++ExprIdx)
	{
		UMaterialExpressionTextureSample Sample = Cast<UMaterialExpressionTextureSample>(Expressions[ExprIdx]);
		if (Sample == nullptr || Sample.Texture == nullptr)
		{
			continue;
		}

		SampleNodes.Add(Sample);
		FString TexPath = Sample.Texture.GetPathName();
		if (TextureUseCounts.Contains(TexPath))
		{
			TextureUseCounts[TexPath] = TextureUseCounts[TexPath] + 1;
		}
		else
		{
			TextureUseCounts.Add(TexPath, 1);
		}
	}

	int32 ConvertedInMat = 0;
	int32 DupTexturesInMat = 0;
	for (auto& __Pair : TextureUseCounts)
	{
		auto TexPath = __Pair.Key;
		auto UseCount = __Pair.Value;
		if (UseCount > 1)
		{
			DupTexturesInMat += 1;
		}
	}

	if (DupTexturesInMat == 0)
	{
		continue;
	}

	DuplicateTextureGroups += DupTexturesInMat;
	for (int32 SIdx = 0; SIdx < SampleNodes.Num(); ++SIdx)
	{
		UMaterialExpressionTextureSample Sample = SampleNodes[SIdx];
		FString TexPath = Sample.Texture.GetPathName();
		if (TextureUseCounts[TexPath] > 1 && Sample.SamplerSource == ESamplerSourceMode::SSM_FromTextureAsset)
		{
			if (ConvertedInMat == 0)
			{
				Material.Modify();
			}
			Sample.Modify();
			Sample.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;
			ConvertedInMat += 1;
		}
	}

	if (ConvertedInMat > 0)
	{
		UMaterialEditingLibrary::RecompileMaterial(Material);
		TotalSamplersConverted += ConvertedInMat;

		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("duplicateTextureCount", DupTexturesInMat);
		Entry.SetNumberField("convertedToSharedWrap", ConvertedInMat);
		UpdatedMaterials.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("duplicateTextureGroupsFound", DuplicateTextureGroups);
Report.SetNumberField("totalSamplersConverted", TotalSamplersConverted);
Report.SetNumberField("updatedMaterialCount", UpdatedMaterials.Num());
Report.SetArrayField("materials", UpdatedMaterials);

UE_LOGFMT(LogAngelscript, Log, "Converted {} duplicate TextureSample nodes to Shared:Wrap across {} materials.", TotalSamplersConverted, UpdatedMaterials.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
