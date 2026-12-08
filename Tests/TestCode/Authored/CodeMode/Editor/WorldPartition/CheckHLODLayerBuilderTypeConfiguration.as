/**
 * @version v1
 * @summary Audits all UHLODLayer assets in the project for builder type, cell size, loading range, and spatial loading configuration errors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-hlod-layer-builder-type-configuration
 */
/**
 * @begin check-hlod-layer-builder-type-configuration
 * @summary Inspects UHLODLayer assets via AssetRegistry and flags invalid Instanced, Merged, Simplified, or Approximate builder settings.
 * @topic CodeMode
 */
TArray<FAssetData> HlodAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("HLODLayer")), HlodAssets);

TMap<FString, int32> BuilderCounts;
FJsonArray MisconfiguredLayers;

for (int32 Index = 0; Index < HlodAssets.Num(); ++Index)
{
	UHLODLayer Layer = Cast<UHLODLayer>(HlodAssets[Index].GetAsset());
	if (Layer == nullptr)
	{
		continue;
	}

	EHLODLayerType LayerType = Layer.GetLayerType();
	FString TypeName = "Custom";
	if (LayerType == EHLODLayerType::Instancing)
	{
		TypeName = "Instanced";
	}
	else if (LayerType == EHLODLayerType::MeshMerge)
	{
		TypeName = "Merged";
	}
	else if (LayerType == EHLODLayerType::MeshSimplify)
	{
		TypeName = "Simplified";
	}
	else if (LayerType == EHLODLayerType::MeshApproximate)
	{
		TypeName = "Approximate";
	}

	int32 PrevCount = 0;
	BuilderCounts.Find(TypeName, PrevCount);
	BuilderCounts.Add(TypeName, PrevCount + 1);

	int32 CellSize = Layer.GetCellSize();
	float64 LoadingRange = Layer.GetLoadingRange();
	bool bSpatiallyLoaded = Layer.IsSpatiallyLoaded();

	bool bInvalidCell = bSpatiallyLoaded && CellSize <= 0;
	bool bInvalidRange = bSpatiallyLoaded && LoadingRange <= 0.0;
	bool bMissingBuilderSettings = (LayerType != EHLODLayerType::Instancing) && (Layer.GetHLODBuilderSettings() == nullptr);

	if (bInvalidCell || bInvalidRange || bMissingBuilderSettings)
	{
		FJsonObject Issue;
		Issue.SetStringField("layerPath", Layer.GetPathName());
		Issue.SetStringField("builderType", TypeName);
		Issue.SetNumberField("cellSize", CellSize);
		Issue.SetNumberField("loadingRange", LoadingRange);
		Issue.SetBoolField("isSpatiallyLoaded", bSpatiallyLoaded);
		Issue.SetBoolField("missingBuilderSettings", bMissingBuilderSettings);
		MisconfiguredLayers.AddObject(Issue);
	}
}

FJsonObject TypeBreakdown;
for (auto& __Pair : BuilderCounts)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	TypeBreakdown.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("totalHLODLayers", HlodAssets.Num());
Report.SetObjectField("builderTypeBreakdown", TypeBreakdown);
Report.SetNumberField("misconfiguredCount", MisconfiguredLayers.Num());
Report.SetArrayField("misconfiguredLayers", MisconfiguredLayers);

if (MisconfiguredLayers.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} misconfigured UHLODLayer assets across {} layers.", MisconfiguredLayers.Num(), HlodAssets.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} UHLODLayer assets with valid builder settings.", HlodAssets.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
