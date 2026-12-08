/**
 * @version v1
 * @summary Detects complex master Materials exceeding mobile instruction budgets that lack a FeatureLevelSwitch or QualitySwitch fallback node.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-materials-no-mobile-feature-level-switch
 */
/**
 * @begin check-materials-no-mobile-feature-level-switch
 * @summary Checks master Materials under /Game/Materials with over 120 SM5 base-pass instructions to verify presence of UMaterialExpressionFeatureLevelSwitch.
 * @topic CodeMode
 */
TArray<FAssetData> MaterialAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials"), MaterialAssets, true);

const int32 ComplexInstructionThreshold = 120;
int32 MasterMaterialsScanned = 0;
int32 ComplexMaterialsCount = 0;
int32 MissingSwitchCount = 0;
FJsonArray MissingSwitchList;

for (int32 Index = 0; Index < MaterialAssets.Num(); ++Index)
{
	FAssetData Asset = MaterialAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Material"))
	{
		continue;
	}

	UMaterial Mat = Cast<UMaterial>(Asset.GetAsset());
	if (Mat == nullptr)
	{
		continue;
	}

	MasterMaterialsScanned += 1;
	int32 Samplers = 0;
	int32 SharedSamplers = 0;
	int32 Sm5PixelInstr = 0;
	int32 Sm5VertInstr = 0;
	MaterialAudit::GetShaderStats(Mat, "SM5", Samplers, SharedSamplers, Sm5PixelInstr, Sm5VertInstr);

	if (Sm5PixelInstr <= ComplexInstructionThreshold)
	{
		continue;
	}

	ComplexMaterialsCount += 1;
	bool bHasFeatureSwitch = MaterialAudit::HasExpressionClass(Mat, "MaterialExpressionFeatureLevelSwitch");
	bool bHasQualitySwitch = MaterialAudit::HasExpressionClass(Mat, "MaterialExpressionQualitySwitch");

	if (!bHasFeatureSwitch && !bHasQualitySwitch)
	{
		MissingSwitchCount += 1;
		FJsonObject Hit;
		Hit.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Hit.SetNumberField("sm5PixelInstructions", Sm5PixelInstr);
		Hit.SetNumberField("sm5VertexInstructions", Sm5VertInstr);
		Hit.SetBoolField("hasFeatureLevelSwitch", bHasFeatureSwitch);
		Hit.SetBoolField("hasQualitySwitch", bHasQualitySwitch);
		MissingSwitchList.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("masterMaterialsScanned", MasterMaterialsScanned);
Report.SetNumberField("complexMaterialsCount", ComplexMaterialsCount);
Report.SetNumberField("missingMobileSwitchCount", MissingSwitchCount);
Report.SetArrayField("missingSwitchMaterials", MissingSwitchList);

if (MissingSwitchCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} complex master materials (>{} instructions) missing FeatureLevelSwitch or QualitySwitch mobile fallbacks.", MissingSwitchCount, ComplexInstructionThreshold);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} complex master materials include mobile FeatureLevelSwitch or QualitySwitch paths.", ComplexMaterialsCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
