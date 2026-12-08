/**
 * @version v1
 * @summary Traverses UHLODLayer parent chains to detect circular parent references and non-monotonic cell size hierarchies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-hlod-hierarchy-parent-chain-cycles
 */
/**
 * @begin check-hlod-hierarchy-parent-chain-cycles
 * @summary Walks UHLODLayer::GetParentLayer() chains across all project HLOD layers to flag cycles, deep chains, or shrinking parent cell sizes.
 * @topic CodeMode
 */
TArray<FAssetData> HlodAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("HLODLayer")), HlodAssets);

const int32 MaxHierarchyDepth = 4;
FJsonArray HierarchyIssues;

for (int32 Index = 0; Index < HlodAssets.Num(); ++Index)
{
	UHLODLayer RootLayer = Cast<UHLODLayer>(HlodAssets[Index].GetAsset());
	if (RootLayer == nullptr)
	{
		continue;
	}

	TMap<FString, bool> Visited;
	Visited.Add(RootLayer.GetPathName(), true);

	UHLODLayer Current = RootLayer;
	int32 Depth = 0;
	bool bHasCycle = false;
	bool bShrinkingCellSize = false;

	while (Current != nullptr)
	{
		UHLODLayer Parent = Current.GetParentLayer();
		if (Parent == nullptr)
		{
			break;
		}

		Depth += 1;
		FString ParentPath = Parent.GetPathName();
		bool bAlreadySeen = false;
		if (Visited.Find(ParentPath, bAlreadySeen))
		{
			bHasCycle = true;
			break;
		}
		Visited.Add(ParentPath, true);

		if (Parent.IsSpatiallyLoaded() && Current.IsSpatiallyLoaded() && Parent.GetCellSize() < Current.GetCellSize())
		{
			bShrinkingCellSize = true;
		}

		Current = Parent;
	}

	if (bHasCycle || bShrinkingCellSize || Depth > MaxHierarchyDepth)
	{
		FJsonObject Issue;
		Issue.SetStringField("layerPath", RootLayer.GetPathName());
		Issue.SetNumberField("chainDepth", Depth);
		Issue.SetBoolField("hasCycle", bHasCycle);
		Issue.SetBoolField("shrinkingParentCellSize", bShrinkingCellSize);
		Issue.SetBoolField("exceedsMaxDepth", Depth > MaxHierarchyDepth);
		HierarchyIssues.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetNumberField("totalHLODLayers", HlodAssets.Num());
Report.SetNumberField("maxHierarchyDepth", MaxHierarchyDepth);
Report.SetNumberField("hierarchyIssueCount", HierarchyIssues.Num());
Report.SetArrayField("hierarchyIssues", HierarchyIssues);

if (HierarchyIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} UHLODLayer hierarchy cycle or cell-size progression errors.", HierarchyIssues.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified acyclic, monotonically expanding HLOD parent hierarchies across {} layers.", HlodAssets.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
