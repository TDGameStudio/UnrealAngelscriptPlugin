/**
 * @version v1
 * @summary Audits Texture2D assets under /Game/Mobile/ against mobile platform resolution and package size budgets using zero-load AssetRegistry tags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * profile-mobile-platform-texture-memory-budget
 */
/**
 * @begin profile-mobile-platform-texture-memory-budget
 * @summary Parses Dimensions and CompressionSettings tags plus package disk size on /Game/Mobile/ textures to flag 4K or uncompressed mobile budget violations.
 * @topic CodeMode
 */
TArray<FAssetData> MobileAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Mobile"), MobileAssets, true);

const int32 MaxMobileTexDim = 1024;
const int64 MaxMobileTexBytes = 2 * 1024 * 1024;
int32 TexturesAudited = 0;
FJsonArray BudgetViolations;

for (int32 Index = 0; Index < MobileAssets.Num(); ++Index)
{
	FAssetData Asset = MobileAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Texture2D"))
	{
		continue;
	}

	TexturesAudited += 1;
	FString DimTag;
	FString CompTag;
	IAssetRegistry::GetAssetTagValue(Asset, FName("Dimensions"), DimTag);
	IAssetRegistry::GetAssetTagValue(Asset, FName("CompressionSettings"), CompTag);
	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(Asset.PackageName);

	int32 Width = 0;
	int32 Height = 0;
	int32 XIdx = DimTag.Find("x");
	if (XIdx > 0)
	{
		Width = String::Conv_StringToInt(DimTag.Left(XIdx));
		Height = String::Conv_StringToInt(DimTag.RightChop(XIdx + 1));
	}

	bool bExceedsDim = Width > MaxMobileTexDim || Height > MaxMobileTexDim;
	bool bUncompressed = CompTag.Contains("VectorDisplacementmap") || CompTag.Contains("HDR");
	bool bExceedsDisk = DiskBytes > MaxMobileTexBytes;

	if (bExceedsDim || bUncompressed || bExceedsDisk)
	{
		FJsonObject Violation;
		Violation.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Violation.SetStringField("dimensions", DimTag);
		Violation.SetStringField("compression", CompTag);
		Violation.SetNumberField("diskSizeKB", DiskBytes / 1024);
		Violation.SetBoolField("exceedsDimensionCap", bExceedsDim);
		Violation.SetBoolField("uncompressedFormat", bUncompressed);
		Violation.SetBoolField("exceedsDiskCap", bExceedsDisk);
		BudgetViolations.AddObject(Violation);
	}
}

FJsonObject Report;
Report.SetNumberField("mobileTexturesAudited", TexturesAudited);
Report.SetNumberField("violationCount", BudgetViolations.Num());
Report.SetArrayField("budgetViolations", BudgetViolations);

if (BudgetViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Mobile texture budget audit found {} textures exceeding 1024px, compression, or 2 MB caps.", BudgetViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} mobile Texture2D assets meet resolution, compression, and disk budgets.", TexturesAudited);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
