/**
 * @version v1
 * @summary Validates that each UHLODLayer maintains safe LoadingRange-to-CellSize ratios to prevent distant HLOD popping gaps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-hlod-cell-size-vs-loading-range-ratios
 */
/**
 * @begin check-hlod-cell-size-vs-loading-range-ratios
 * @summary Checks UHLODLayer LoadingRange against CellSize and parent tier LoadingRange to flag under-buffered HLOD streaming transitions.
 * @topic CodeMode
 */
const float64 MinLoadingToCellRatio = 1.5;

TArray<FAssetData> HlodAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("HLODLayer")), HlodAssets);

FJsonArray RatioViolations;
int32 SpatiallyLoadedLayers = 0;

for (int32 Index = 0; Index < HlodAssets.Num(); ++Index)
{
	UHLODLayer Layer = Cast<UHLODLayer>(HlodAssets[Index].GetAsset());
	if (Layer == nullptr || !Layer.IsSpatiallyLoaded())
	{
		continue;
	}

	SpatiallyLoadedLayers += 1;
	float64 CellSize = float64(Layer.GetCellSize());
	float64 LoadingRange = Layer.GetLoadingRange();
	float64 Ratio = CellSize > 0.0 ? (LoadingRange / CellSize) : 0.0;

	bool bRatioTooLow = Ratio < MinLoadingToCellRatio;
	bool bParentRangeTooSmall = false;

	UHLODLayer Parent = Layer.GetParentLayer();
	if (Parent != nullptr && Parent.IsSpatiallyLoaded())
	{
		if (Parent.GetLoadingRange() <= LoadingRange)
		{
			bParentRangeTooSmall = true;
		}
	}

	if (bRatioTooLow || bParentRangeTooSmall)
	{
		FJsonObject Issue;
		Issue.SetStringField("layerPath", Layer.GetPathName());
		Issue.SetNumberField("cellSize", CellSize);
		Issue.SetNumberField("loadingRange", LoadingRange);
		Issue.SetNumberField("loadingToCellRatio", Ratio);
		Issue.SetBoolField("ratioBelowMinimum", bRatioTooLow);
		Issue.SetBoolField("parentRangeNotGreater", bParentRangeTooSmall);
		RatioViolations.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetNumberField("spatiallyLoadedLayers", SpatiallyLoadedLayers);
Report.SetNumberField("minLoadingToCellRatio", MinLoadingToCellRatio);
Report.SetNumberField("ratioViolationCount", RatioViolations.Num());
Report.SetArrayField("ratioViolations", RatioViolations);

if (RatioViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} HLOD layers with insufficient LoadingRange-to-CellSize ratios.", RatioViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Validated LoadingRange-to-CellSize ratios across {} spatially loaded HLOD layers.", SpatiallyLoadedLayers);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
