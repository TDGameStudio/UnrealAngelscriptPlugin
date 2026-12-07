/**
 * @version v1
 * @summary Audits RuntimeVirtualTexture assets in /Game for oversized virtual page tables, excessive tile sizes, and unoptimized physical pools.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * inspect-rvt-asset-tile-size-and-mip-budget
 */
/**
 * @begin inspect-rvt-asset-tile-size-and-mip-budget
 * @summary Inspects URuntimeVirtualTexture TileCount, TileSize, TileBorderSize, and MaterialType settings against project virtual memory budgets.
 * @topic CodeMode
 */
int32 MaxRecommendedTileCount = 1024;
int32 MaxRecommendedTileSize = 512;

TArray<FAssetData> RvtAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/Engine", n"RuntimeVirtualTexture"), RvtAssets);

FJsonArray OverBudgetRvts;
int32 InspectedCount = 0;

for (int32 Index = 0; Index < RvtAssets.Num(); ++Index)
{
	FString PackageStr = f"{RvtAssets[Index].PackageName}";
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	URuntimeVirtualTexture RvtAsset = Cast<URuntimeVirtualTexture>(RvtAssets[Index].GetAsset());
	if (RvtAsset == nullptr)
	{
		continue;
	}

	InspectedCount += 1;
	FRvtAssetMetrics Metrics = TextureAudit::GetRuntimeVirtualTextureMetrics(RvtAsset);

	bool bExcessiveTiles = Metrics.TileCount > MaxRecommendedTileCount;
	bool bExcessiveTileSize = Metrics.TileSize > MaxRecommendedTileSize;
	bool bLargeBorder = Metrics.TileBorderSize > 4;

	if (bExcessiveTiles || bExcessiveTileSize || bLargeBorder)
	{
		FJsonObject Entry;
		Entry.SetStringField("assetPath", RvtAsset.GetPathName());
		Entry.SetNumberField("tileCount", Metrics.TileCount);
		Entry.SetNumberField("tileSize", Metrics.TileSize);
		Entry.SetNumberField("tileBorderSize", Metrics.TileBorderSize);
		Entry.SetStringField("materialType", Metrics.MaterialTypeName);
		Entry.SetNumberField("virtualResolutionPx", Metrics.TileCount * Metrics.TileSize);
		OverBudgetRvts.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedRvtAssets", InspectedCount);
Report.SetNumberField("maxRecommendedTileCount", MaxRecommendedTileCount);
Report.SetNumberField("maxRecommendedTileSize", MaxRecommendedTileSize);
Report.SetNumberField("overBudgetCount", OverBudgetRvts.Num());
Report.SetArrayField("overBudgetRvts", OverBudgetRvts);

if (OverBudgetRvts.Num() > 0)
{
	Warning(f"Found {OverBudgetRvts.Num()} RuntimeVirtualTexture assets exceeding tile count, tile size, or border budgets.");
}
else
{
	Log(f"All {InspectedCount} RuntimeVirtualTexture assets fit within tile and page-table budgets.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
