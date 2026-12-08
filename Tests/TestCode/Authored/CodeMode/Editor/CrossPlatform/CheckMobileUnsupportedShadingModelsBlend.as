/**
 * @version v1
 * @summary Scans Materials for ShadingModels and BlendModes that are unsupported or prohibitively expensive under Mobile Forward Shading ES3.1 and Metal.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * check-mobile-unsupported-shading-models-blend
 */
/**
 * @begin check-mobile-unsupported-shading-models-blend
 * @summary Inspects Material ShadingModel and BlendMode properties under /Game/Characters and /Game/Environment to flag Hair, SubsurfaceProfile, SingleLayerWater, and ThinTranslucent usage on mobile.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);
TArray<FAssetData> EnvAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), EnvAssets, true);
for (int32 AddIdx = 0; AddIdx < EnvAssets.Num(); ++AddIdx)
{
	Assets.Add(EnvAssets[AddIdx]);
}

int32 MaterialsChecked = 0;
TMap<FString, int32> DisallowedModelCounts;
FJsonArray Violations;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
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
	FString ShadingModelStr;
	FString BlendModeStr;
	FString MobileHighQualityBrdf;
	CodeMode::Reflection::GetPropertyText(Mat, "ShadingModel", ShadingModelStr);
	CodeMode::Reflection::GetPropertyText(Mat, "BlendMode", BlendModeStr);
	CodeMode::Reflection::GetPropertyText(Mat, "bMobileHighQualityBRDF", MobileHighQualityBrdf);

	bool bUnsupportedShading = ShadingModelStr.Contains("SubsurfaceProfile")
		|| ShadingModelStr.Contains("Hair")
		|| ShadingModelStr.Contains("SingleLayerWater")
		|| ShadingModelStr.Contains("ThinTranslucent")
		|| ShadingModelStr.Contains("Eye");
	bool bExpensiveBlend = BlendModeStr.Contains("AlphaComposite") || BlendModeStr.Contains("AlphaHoldout");

	if (bUnsupportedShading || bExpensiveBlend)
	{
		int32 PrevCount = 0;
		if (DisallowedModelCounts.Find(ShadingModelStr, PrevCount))
		{
			DisallowedModelCounts[ShadingModelStr] = PrevCount + 1;
		}
		else
		{
			DisallowedModelCounts.Add(ShadingModelStr, 1);
		}

		FJsonObject Issue;
		Issue.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Issue.SetStringField("shadingModel", ShadingModelStr);
		Issue.SetStringField("blendMode", BlendModeStr);
		Issue.SetBoolField("unsupportedOnMobile", bUnsupportedShading);
		Issue.SetBoolField("mobileHighQualityBrdf", MobileHighQualityBrdf == "True");
		Violations.AddObject(Issue);
	}
}

FJsonObject ModelBreakdown;
for (auto& __Pair : DisallowedModelCounts)
{
	auto ModelKey = __Pair.Key;
	auto ModelCount = __Pair.Value;
	ModelBreakdown.SetNumberField(ModelKey, ModelCount);
}

FJsonObject Report;
Report.SetNumberField("materialsChecked", MaterialsChecked);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetObjectField("disallowedModelBreakdown", ModelBreakdown);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Mobile shading model audit flagged {} materials using unsupported or high-cost mobile ShadingModels/BlendModes.", Violations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Mobile shading model audit passed across {} materials.", MaterialsChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
