/**
 * @version v1
 * @summary Audits Materials under /Game/Mobile for ES3.1 and Vulkan Mobile Forward Shading texture sampler counts exceeding the hardware 8-sampler limit.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-mobile-es31-mat-texture-sampler-limit
 */
/**
 * @begin check-mobile-es31-mat-texture-sampler-limit
 * @summary Queries MaterialAudit::GetShaderStats for ES3_1 feature level to flag materials exceeding 8 unique texture samplers or lacking shared sampler wrap sources.
 * @topic CodeMode
 */
TArray<FAssetData> MaterialAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Mobile", MaterialAssets, true);

const int32 Es31HardSamplerCap = 8;
const int32 Es31SharedSamplerCap = 16;
int32 MaterialsScanned = 0;
int32 OverHardCapCount = 0;
int32 OverSharedCapCount = 0;
FJsonArray SamplerViolations;

for (int32 Index = 0; Index < MaterialAssets.Num(); ++Index)
{
	FAssetData Asset = MaterialAssets[Index];
	if (Asset.AssetClassPath.AssetName != n"Material")
	{
		continue;
	}

	UMaterial Mat = Cast<UMaterial>(Asset.GetAsset());
	if (Mat == nullptr)
	{
		continue;
	}

	MaterialsScanned += 1;
	int32 TextureSamplers = 0;
	int32 SharedSamplers = 0;
	int32 PixelInstructions = 0;
	int32 VertexInstructions = 0;
	MaterialAudit::GetShaderStats(Mat, "ES3_1", TextureSamplers, SharedSamplers, PixelInstructions, VertexInstructions);

	bool bExceedsHard = TextureSamplers > Es31HardSamplerCap;
	bool bExceedsShared = SharedSamplers > Es31SharedSamplerCap;
	if (bExceedsHard)
	{
		OverHardCapCount += 1;
	}
	if (bExceedsShared)
	{
		OverSharedCapCount += 1;
	}

	if (bExceedsHard || bExceedsShared)
	{
		FJsonObject Hit;
		Hit.SetStringField("packageName", f"{Asset.PackageName}");
		Hit.SetNumberField("textureSamplers", TextureSamplers);
		Hit.SetNumberField("sharedSamplers", SharedSamplers);
		Hit.SetNumberField("es31SamplerLimit", Es31HardSamplerCap);
		Hit.SetNumberField("pixelInstructions", PixelInstructions);
		SamplerViolations.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("materialsScanned", MaterialsScanned);
Report.SetNumberField("overHardSamplerCapCount", OverHardCapCount);
Report.SetNumberField("overSharedSamplerCapCount", OverSharedCapCount);
Report.SetArrayField("violations", SamplerViolations);

if (SamplerViolations.Num() > 0)
{
	Warning(f"Mobile ES3.1 sampler audit flagged {SamplerViolations.Num()} materials exceeding the {Es31HardSamplerCap}-sampler mobile hardware limit.");
}
else
{
	Log(f"Mobile ES3.1 sampler audit passed across {MaterialsScanned} materials.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
