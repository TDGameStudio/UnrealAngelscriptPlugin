/**
 * @version v1
 * @summary Audits Materials for Mobile ES3.1 pixel shader instruction overruns, unguarded Custom HLSL nodes, and unsupported SceneTexture lookups.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-mobile-mat-instruction-count-custom-hlsl
 */
/**
 * @begin check-mobile-mat-instruction-count-custom-hlsl
 * @summary Checks Materials under /Game/Materials for ES3_1 pixel instructions > 180 and UMaterialExpressionCustom HLSL blocks missing ES3_1_PROFILE preprocessor guards.
 * @topic CodeMode
 */
TArray<FAssetData> MatAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials"), MatAssets, true);

const int32 MaxMobilePixelInstructions = 180;
int32 MaterialsChecked = 0;
int32 OverInstructionCount = 0;
int32 UnguardedCustomHlslCount = 0;
int32 UnsupportedSceneTexCount = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < MatAssets.Num(); ++Index)
{
	FAssetData Asset = MatAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Material"))
	{
		continue;
	}

	UMaterial Mat = Cast<UMaterial>(Asset.GetAsset());
	if (Mat == nullptr)
	{
		continue;
	}

	MaterialsChecked += 1;
	int32 Samplers = 0;
	int32 SharedSamplers = 0;
	int32 PixelInstr = 0;
	int32 VertexInstr = 0;
	MaterialAudit::GetShaderStats(Mat, "ES3_1", Samplers, SharedSamplers, PixelInstr, VertexInstr);

	TArray<FString> CustomHlslBlocks;
	MaterialAudit::GetCustomExpressionHlslCode(Mat, CustomHlslBlocks);

	bool bHasUnguardedCustom = false;
	for (int32 BlockIdx = 0; BlockIdx < CustomHlslBlocks.Num(); ++BlockIdx)
	{
		FString Code = CustomHlslBlocks[BlockIdx];
		if (!Code.Contains("ES3_1_PROFILE") && !Code.Contains("FEATURE_LEVEL"))
		{
			bHasUnguardedCustom = true;
			break;
		}
	}

	bool bUsesUnsupportedSceneTex = MaterialAudit::HasExpressionClass(Mat, "MaterialExpressionSceneTexture")
		&& !MaterialAudit::IsPostProcessDomain(Mat);
	bool bOverInstr = PixelInstr > MaxMobilePixelInstructions;

	if (bOverInstr)
	{
		OverInstructionCount += 1;
	}
	if (bHasUnguardedCustom)
	{
		UnguardedCustomHlslCount += 1;
	}
	if (bUsesUnsupportedSceneTex)
	{
		UnsupportedSceneTexCount += 1;
	}

	if (bOverInstr || bHasUnguardedCustom || bUsesUnsupportedSceneTex)
	{
		FJsonObject Hit;
		Hit.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Hit.SetNumberField("es31PixelInstructions", PixelInstr);
		Hit.SetNumberField("es31VertexInstructions", VertexInstr);
		Hit.SetNumberField("customHlslNodeCount", CustomHlslBlocks.Num());
		Hit.SetBoolField("unguardedCustomHlsl", bHasUnguardedCustom);
		Hit.SetBoolField("unsupportedSceneTexture", bUsesUnsupportedSceneTex);
		Violations.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("materialsChecked", MaterialsChecked);
Report.SetNumberField("overInstructionCount", OverInstructionCount);
Report.SetNumberField("unguardedCustomHlslCount", UnguardedCustomHlslCount);
Report.SetNumberField("unsupportedSceneTextureCount", UnsupportedSceneTexCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Mobile shader compliance audit flagged {} materials ({} >{} pixel instrs, {} unguarded Custom HLSL).", Violations.Num(), OverInstructionCount, MaxMobilePixelInstructions, UnguardedCustomHlslCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Mobile shader compliance audit passed across {} materials.", MaterialsChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
