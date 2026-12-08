/**
 * @version v1
 * @summary Audits TextureCube and TextureRenderTarget2D assets for uncompressed HDR formats and excessive GPU memory allocation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * inspect-cube-map-render-target-budget
 */
/**
 * @begin inspect-cube-map-render-target-budget
 * @summary Measures VRAM of UTextureCube and UTextureRenderTarget2D assets via CalcTextureMemorySizeEnum and flags RTF_RGBA32f or > 2048px targets.
 * @topic CodeMode
 */
TArray<FAssetData> RenderTargets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("TextureRenderTarget2D")), RenderTargets);

TArray<FAssetData> CubeMaps;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("TextureCube")), CubeMaps);

FJsonArray Offenders;
int64 TotalBytes = 0;

for (int32 Index = 0; Index < RenderTargets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", RenderTargets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UTextureRenderTarget2D RenderTarget = Cast<UTextureRenderTarget2D>(RenderTargets[Index].GetAsset());
	if (RenderTarget == nullptr)
	{
		continue;
	}

	int64 MemBytes = TextureAudit::CalcVRAMBytes(RenderTarget, ETextureMipCount::TMC_AllMips);
	TotalBytes += MemBytes;
	bool bHeavyFormat = RenderTarget.RenderTargetFormat == ETextureRenderTargetFormat::RTF_RGBA32f;
	bool bLargeRes = RenderTarget.SizeX > 2048 || RenderTarget.SizeY > 2048;

	if (bHeavyFormat || bLargeRes)
	{
		FJsonObject Entry;
		Entry.SetStringField("assetPath", RenderTarget.GetPathName());
		Entry.SetStringField("assetType", "TextureRenderTarget2D");
		Entry.SetNumberField("width", RenderTarget.SizeX);
		Entry.SetNumberField("height", RenderTarget.SizeY);
		Entry.SetStringField("format", FString::Format("{}", RenderTarget.RenderTargetFormat));
		Entry.SetNumberField("vramMB", float64(MemBytes) / (1024.0 * 1024.0));
		Offenders.AddObject(Entry);
	}
}

for (int32 Index = 0; Index < CubeMaps.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", CubeMaps[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UTextureCube Cube = Cast<UTextureCube>(CubeMaps[Index].GetAsset());
	if (Cube == nullptr)
	{
		continue;
	}

	int64 MemBytes = TextureAudit::CalcVRAMBytes(Cube, ETextureMipCount::TMC_AllMips);
	TotalBytes += MemBytes;

	if (MemBytes > 16 * 1024 * 1024)
	{
		FJsonObject Entry;
		Entry.SetStringField("assetPath", Cube.GetPathName());
		Entry.SetStringField("assetType", "TextureCube");
		Entry.SetNumberField("width", Cube.GetSizeX());
		Entry.SetNumberField("height", Cube.GetSizeY());
		Entry.SetNumberField("vramMB", float64(MemBytes) / (1024.0 * 1024.0));
		Offenders.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("totalRenderTargetAndCubeMB", float64(TotalBytes) / (1024.0 * 1024.0));
Report.SetNumberField("offenderCount", Offenders.Num());
Report.SetArrayField("offenders", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Audited RenderTargets and CubeMaps totaling {} MB; flagged {} offenders.", float64(TotalBytes) / (1024.0 * 1024.0), Offenders.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
